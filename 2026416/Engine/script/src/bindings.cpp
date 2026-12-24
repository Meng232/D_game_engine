/*
 * bindings 实现：用 Duktape C API 注册 C 函数到 ctx。
 * duk_push_c_function + duk_put_prop_string：把 C 回调挂到 JS 对象上。
 * JS 调用 ctx.spawnEntity() 时会进入 duk_spawnEntity 等。
 */
#include "bindings.hpp"
#include "scriptEngine.hpp"
#include "../../startup/gameCore.h"
#include "../../gg/ecs/querier.hpp"
#include "../../startup/src/RenderCore/renderCore.h"
#include "../../startup/src/RenderCore/RenderVirtualSceneManager/virtualSceneManager.h"
#include "../../startup/src/component/sceneSystem.h"
#include "../../startup/src/component/basisComponent.h"
#include "../../startup/src/globalAllocation/levelBase/mixin/overlayMixin.hpp"
#include "../../startup/src/globalAllocation/levelBase/mixin/timerMixin.hpp"
#include "../../startup/src/globalAllocation/levelBase/levelBase.hpp"
#include "../../startup/src/globalAllocation/levelManager.hpp"
#include <duktape.h>
#include <unordered_map>
#include <functional>
#include <string>
#include <vector>
#include <cstring>
#include <iostream>

namespace script {

// 当前帧的 cmd/adm/level，供各 duk_* 回调使用
struct ScriptRunContext {
	gg::Commands* cmd{ nullptr };
	gg::WorldAdmin* adm{ nullptr };
	LevelBase* level{ nullptr };
};
static ScriptRunContext g_run;

/// 将 C 函数注册到栈顶对象的指定属性。调用前需保证目标对象在栈顶
static void bindFunc(duk_context* ctx, const char* name, duk_c_function fn, duk_idx_t nargs) {
	duk_push_c_function(ctx, fn, nargs);
	duk_put_prop_string(ctx, -2, name);
}

/// 返回值封装：推入栈并返回 1
static duk_ret_t dukRetUint(duk_context* ctx, duk_uint_t v) { duk_push_uint(ctx, v); return 1; }
static duk_ret_t dukRetNumber(duk_context* ctx, double v) { duk_push_number(ctx, v); return 1; }
static duk_ret_t dukRetBoolean(duk_context* ctx, bool v) { duk_push_boolean(ctx, v); return 1; }
static duk_ret_t dukRetPointer(duk_context* ctx, void* v) { duk_push_pointer(ctx, v); return 1; }
static duk_ret_t dukRetNone(duk_context*) { return 0; }

// 从 Duktape 栈上按索引取参数（addComponent 的 arg1, arg2, ...）
struct ScriptArgs {
	duk_context* ctx;
	int startIdx;
	std::string getString(int i) const { return duk_require_string(ctx, startIdx + i); }
	double getNumber(int i) const { return duk_require_number(ctx, startIdx + i); }
	uint32_t getUint(int i) const { return (uint32_t)duk_require_uint(ctx, startIdx + i); }
};

// 组件名 -> 添加该组件的 lambda，根据 schema 从栈取参并 addComponent<T>
using AddComponentFn = std::function<void(gg::Commands&, gg::EntityID, const ScriptArgs&)>;
static std::unordered_map<std::string, AddComponentFn> g_addRegistry;

// 惰性初始化：按组件名注册 Position、Rotation、MeshPath 等
static void registerAddBindings() {
	if (!g_addRegistry.empty()) return;
	g_addRegistry["Position"] = [](gg::Commands& cmd, gg::EntityID e, const ScriptArgs& a) {
		cmd.addComponent<Position>(e, Position((f32)a.getNumber(0), (f32)a.getNumber(1), (f32)a.getNumber(2)));
	};
	g_addRegistry["Rotation"] = [](gg::Commands& cmd, gg::EntityID e, const ScriptArgs& a) {
		cmd.addComponent<Rotation>(e, Rotation((f32)a.getNumber(0), (f32)a.getNumber(1), (f32)a.getNumber(2)));
	};
	g_addRegistry["MeshPath"] = [](gg::Commands& cmd, gg::EntityID e, const ScriptArgs& a) {
		bool useSceneMat = false;
		if (g_run.adm) {
			gg::Querier q(*g_run.adm);
			useSceneMat = q.isHasComponent<RC::Material>(e) || q.isHasComponent<RC::ShaderMaterial>(e);
		}
		cmd.addComponent<RC::MeshPath>(e, RC::MeshPath(a.getString(0), useSceneMat));
	};
	// MaterialType: 0 Phong, 1 PBR, 2 Basic, 3 Custom（与 RC::MaterialType 枚举顺序一致）
	g_addRegistry["Material"] = [](gg::Commands& cmd, gg::EntityID e, const ScriptArgs& a) {
		auto t = static_cast<RC::MaterialType>((int)a.getNumber(0));
		cmd.addComponent<RC::Material>(e, RC::Material(t));
	};
	g_addRegistry["MousePick"] = [](gg::Commands& cmd, gg::EntityID e, const ScriptArgs&) {
		cmd.addComponent<RC::MousePick>(e, RC::MousePick());
	};
	g_addRegistry["AnimationState"] = [](gg::Commands& cmd, gg::EntityID e, const ScriptArgs& a) {
		cmd.addComponent<RC::AnimationState>(e, RC::AnimationState((f32)a.getNumber(0), a.getUint(1), (f32)a.getNumber(2)));
	};
}

// ctx.spawnEntity() -> 创建空实体，返回 EntityID
static duk_ret_t duk_spawnEntity(duk_context* ctx) {
	if (!g_run.cmd) return DUK_RET_TYPE_ERROR;
	return dukRetUint(ctx, g_run.cmd->spawnEntity<>());
}

// ctx.addComponent(ent, name, arg1, arg2, ...) -> 按 name 查 g_addRegistry 分发
static duk_ret_t duk_addComponent(duk_context* ctx) {
	if (!g_run.cmd) return DUK_RET_TYPE_ERROR;
	int n = duk_get_top(ctx);
	if (n < 2) return DUK_RET_TYPE_ERROR;
	gg::EntityID ent = (gg::EntityID)duk_require_uint(ctx, 0);
	const char* name = duk_require_string(ctx, 1);

	if (strcmp(name, "RenderObject") == 0) {
		if (!g_run.level) return DUK_RET_TYPE_ERROR;
		g_run.cmd->addComponent<RC::RenderObject>(ent, RC::RenderObject(static_cast<LevelBase*>(g_run.level)));
		return 0;
	}
	auto it = g_addRegistry.find(name);
	if (it == g_addRegistry.end()) {
		duk_error(ctx, DUK_ERR_TYPE_ERROR, "Unknown component: %s", name);
		return DUK_RET_TYPE_ERROR;
	}
	ScriptArgs a{ ctx, 2 };
	it->second(*g_run.cmd, ent, a);
	return 0;
}

// ctx.vv.create / setSkybox / rotateLocal：视口、天空盒、相机旋转
static duk_ret_t duk_vvCreate(duk_context* ctx) {
	int n = duk_get_top(ctx);
	if (n < 2) return DUK_RET_TYPE_ERROR;
	const char* cam = duk_require_string(ctx, 0);
	const char* scene = duk_require_string(ctx, 1);
	u32 fboW = n > 2 ? (u32)duk_to_uint(ctx, 2) : 256;
	u32 fboH = n > 3 ? (u32)duk_to_uint(ctx, 3) : 256;
	int vpX = n > 4 ? (int)duk_to_int(ctx, 4) : 0;
	int vpY = n > 5 ? (int)duk_to_int(ctx, 5) : 0;
	int vpW = n > 6 ? (int)duk_to_int(ctx, 6) : 0;
	int vpH = n > 7 ? (int)duk_to_int(ctx, 7) : 0;
	auto ptr = RC::VirtualView::create(cam, scene, fboW, fboH, 0u, vpX, vpY, vpW, vpH);
	return dukRetPointer(ctx, ptr.get());
}

static duk_ret_t duk_vvSetSkybox(duk_context* ctx) {
	int n = duk_get_top(ctx);
	if (n < 2) return DUK_RET_TYPE_ERROR;
	const char* scene = duk_require_string(ctx, 0);
	duk_require_object(ctx, 1);
	std::vector<std::string> paths;
	duk_enum(ctx, 1, DUK_ENUM_ARRAY_INDICES_ONLY);
	while (duk_next(ctx, -1, 1)) {
		paths.push_back(duk_to_string(ctx, -1));
		duk_pop_2(ctx);
	}
	duk_pop(ctx);
	return dukRetBoolean(ctx, RC::VirtualView::setSkybox(scene, paths));
}

static duk_ret_t duk_vvRotateLocal(duk_context* ctx) {
	int n = duk_get_top(ctx);
	if (n < 4) return DUK_RET_TYPE_ERROR;
	const char* cam = duk_require_string(ctx, 0);
	double x = duk_to_number(ctx, 1), y = duk_to_number(ctx, 2), z = duk_to_number(ctx, 3);
	RC::VirtualView::rotateLocal(cam, (f32)x, (f32)y, (f32)z);
	return dukRetNone(ctx);
}

// ctx.print(msg) -> 输出到控制台，便于 JS 调试
static duk_ret_t duk_print(duk_context* ctx) {
	if (duk_get_top(ctx) >= 1)
		std::cout << "[JS] " << duk_to_string(ctx, 0) << std::endl;
	return dukRetNone(ctx);
}

static duk_ret_t duk_getDeltaTime(duk_context* ctx) {
	return dukRetNumber(ctx, static_cast<double>(TimerManager::getInstance()->getLastFrameTime()));
}

static duk_ret_t duk_activateOverlay(duk_context* ctx) {
	if (g_run.level) g_run.level->activateOverlayIfSupported();
	return dukRetNone(ctx);
}

// 通过 LevelManager 查找当前 level 对应的 State*
static LevelSys::State* getLevelStatePtr() {
	if (!g_run.level) return nullptr;
	for (const auto& info : LevelManager::getInstance()->getLevels()) {
		if (info->mLevel.get() == g_run.level) return info->mStatePtr;
	}
	return nullptr;
}

// ctx.getLevelState() -> 返回当前 Level 的 State 枚举值 (0~4)
static duk_ret_t duk_getLevelState(duk_context* ctx) {
	auto* ptr = getLevelStatePtr();
	if (!ptr) { duk_push_undefined(ctx); return 1; }
	duk_push_int(ctx, static_cast<int>(*ptr));
	return 1;
}

// ctx.setLevelState(val) -> 设置当前 Level 的 State，val 为 0~4
static duk_ret_t duk_setLevelState(duk_context* ctx) {
	auto* ptr = getLevelStatePtr();
	if (!ptr) return 0;
	int val = duk_require_int(ctx, 0);
	if (val < 0 || val > 4) return duk_error(ctx, DUK_ERR_TYPE_ERROR, "LevelState must be 0~4");
	*ptr = static_cast<LevelSys::State>(val);
	return 0;
}

// ctx.getPickedEntity() -> 返回本帧鼠标点击到的实体 ID，未点击到则返回 undefined
static duk_ret_t duk_getPickedEntity(duk_context* ctx) {
	auto im = RC::RenderCore::getInstance()->getInputManager();
	if (!im) { duk_push_undefined(ctx); return 1; }
	auto picked = im->getPickedEntity();
	if (picked.has_value()) {
		duk_push_uint(ctx, static_cast<duk_uint_t>(*picked));
	} else {
		duk_push_undefined(ctx);
	}
	return 1;
}

#include "bindings_auto.inc"

// 构造 ctx 对象并设为全局 "ctx"，供 script.call("init"/"update") 时传入
void setupScriptContext(ScriptVM vm, gg::Commands* cmd, gg::WorldAdmin* adm, LevelBase* level) {
	duk_hthread* duk = static_cast<duk_hthread*>(vm);
	g_run.cmd = cmd;
	g_run.adm = adm;
	g_run.level = level;
	registerAddBindings();

	duk_push_object(duk);
	bindFunc(duk, "spawnEntity", duk_spawnEntity, 0);
	bindFunc(duk, "addComponent", duk_addComponent, DUK_VARARGS);

	duk_push_object(duk);
	bindFunc(duk, "create", duk_vvCreate, DUK_VARARGS);
	bindFunc(duk, "setSkybox", duk_vvSetSkybox, DUK_VARARGS);
	bindFunc(duk, "rotateLocal", duk_vvRotateLocal, DUK_VARARGS);
	duk_put_prop_string(duk, -2, "vv");

	bindFunc(duk, "print", duk_print, 1);
	bindFunc(duk, "getDeltaTime", duk_getDeltaTime, 0);
	bindFunc(duk, "activateOverlay", duk_activateOverlay, 0);
	bindFunc(duk, "getPickedEntity", duk_getPickedEntity, 0);
	bindFunc(duk, "getLevelState", duk_getLevelState, 0);
	bindFunc(duk, "setLevelState", duk_setLevelState, 1);
	// ctx.LevelState 枚举常量: Null=0, WaitActive=1, Active=2, Stop=3, Destroy=4
	duk_push_object(duk);
	duk_push_int(duk, 0); duk_put_prop_string(duk, -2, "Null");
	duk_push_int(duk, 1); duk_put_prop_string(duk, -2, "WaitActive");
	duk_push_int(duk, 2); duk_put_prop_string(duk, -2, "Active");
	duk_push_int(duk, 3); duk_put_prop_string(duk, -2, "Stop");
	duk_push_int(duk, 4); duk_put_prop_string(duk, -2, "Destroy");
	duk_put_prop_string(duk, -2, "LevelState");
	registerAutoBindings(duk);
	duk_push_pointer(duk, level);
	duk_put_prop_string(duk, -2, "level");

	duk_put_global_string(duk, "ctx");
}

} // namespace script
