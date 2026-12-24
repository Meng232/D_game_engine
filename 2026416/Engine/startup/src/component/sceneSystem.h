#pragma once
#include "gameCore.h"
#include "../RenderCore/renderCore.h"
#include "../RenderCore/RenderMeshOverlayManager/meshOverlayManager.h"
#include "basisComponent.h"
#include "../globalAllocation/levelBase/mixin/overlayMixin.hpp"
#include <variant>
#include <type_traits>
namespace RC {

// 场景归属：Overlay(level*) | Scene(sceneName) | Main(默认)
using RenderDest = std::variant<std::monostate, u32, std::string>;

/// 动画组件：持有时间、片段索引、过渡时长，由 basicUpdateAnimation 驱动
struct AnimationState : public WorldChange<AnimationState> {
	float mTime{ 0.0f };
	u32 mClipIndex{ 0 };
	std::string mClipName;
	float mCrossfadeDuration{ 0.2f };

	AnimationState() = default;

	AnimationState(float _time, u32 _index, float _duration) : mTime(_time), mClipIndex(_index), mCrossfadeDuration(_duration) {}
	AnimationState(float _time, std::string _name, float _duration) : mTime(_time), mClipName(_name), mCrossfadeDuration(_duration) {}

	void setClipIndex(u32 idx) { auto a = markOnExit(); mClipIndex = idx; mClipName.clear(); }
	void setClipByName(const std::string& name) { auto a = markOnExit(); mClipName = name; }
	void setTime(float t) { auto a = markOnExit(); mTime = t; }
	void setCrossfadeDuration(float s) { auto a = markOnExit(); mCrossfadeDuration = s; }
};

struct RenderObject {
	RenderDest mDest;
	

private:
	explicit RenderObject(RenderDest dest) : mDest(std::move(dest)) {}

public:
	// 归属 overlay：传入继承 OverlayMixin 的 Level 的 this
	// 排除 char* 等，避免 "game" 等字符串字面量被误匹配为 overlay
	template<typename T, typename = std::enable_if_t<!std::is_same_v<std::remove_cv_t<T>, char>>>
	RenderObject(T* level) : RenderObject(static_cast<u32>(OverlayLayerIdGen<T>::Get())) {
		(void)level;
	}
	/// 归属 overlay：层 id 由 MeshOverlayManager::createLayer<T>() 创建
	explicit RenderObject(u32 overlayLayerId) : mDest(overlayLayerId) {}
	// 归属命名场景（VirtualSceneManager 的 scene）
	explicit RenderObject(std::string sceneName) : RenderObject(RenderDest(std::move(sceneName))) {}
	explicit RenderObject(const char* sceneName) : RenderObject(std::string(sceneName)) {}
	// 归属主场景 mScene（默认）
	RenderObject() : RenderObject(RenderDest{}) {}
};

struct RenderSucceed {
};

struct PointsMesh 
{
	PointsMesh(u32 id) 
	{
		auto scm = RenderCore::getInstance()->getSceneManager();
		scm->createObject(id);
	}
};

struct MeshPath 
{
	std::string path;
	bool useSceneMaterial{ false };
	MeshPath(std::string _p) : path(std::move(_p)) {}
	MeshPath(std::string _p, bool useMat) : path(std::move(_p)), useSceneMaterial(useMat) {}
};

/// 与 MeshPath 的 .png/.jpg 2D 路径配合：overlay 平面在世界空间中的宽、高（sceneSystem → create2DPlaneWithTexture）
struct OverlayPlaneExtent {
	f32 width{ 1.0f };
	f32 height{ 1.0f };
	OverlayPlaneExtent() = default;
	OverlayPlaneExtent(f32 w, f32 h) : width(w), height(h) {}
};

/// 若存在：2D overlay 平面按不透明绘制（适合全屏背景图）
struct OverlayPlaneOpaque {
};

/// 鼠标拾取组件：继承 WorldChange 以支持延迟系统，确保处理时有 entity
struct MousePick : public WorldChange<MousePick> {
	MousePick() = default;

	static constexpr int MEMORY = 4196;
};

template<typename T>
struct VboInfo {
	std::string name;
	i32 size;
	std::vector<T> vbo;

	VboInfo() {}
	// 只保留一个构造函数，避免重载歧义；用 std::move 支持移动
	VboInfo(std::string _n, i32 _s, std::vector<T> _v)
		: name(std::move(_n)), size(_s), vbo(std::move(_v)) {}
};
template<typename T>
VboInfo<T> makeVbo(std::string _n, i32 _s, std::vector<T> _v) {
	return VboInfo<T>(_n, _s, std::move(_v)); 
};

template<typename T>
VboInfo<T> makeVbo(std::string&& _n, i32 _s, std::vector<T>&& _v) {
	return VboInfo<T>(std::forward<std::string>(_n), _s, std::forward<std::vector<T>>(_v));
}

	struct Vbo {

	Vbo() {}
	Vbo(Vbo&&) = default;
	Vbo(const Vbo&) = default;
	Vbo& operator=(Vbo&&) = default;
	Vbo& operator=(const Vbo&) = default;

	std::vector<std::variant<VboInfo<u32>, VboInfo<f32>> > vbos;

	/// 支持拷贝和移动：传左值会拷贝，传 std::move(x) 会移动
	template<typename T>
	void addVbo(std::string name, i32 size, std::vector<T> data) {
		vbos.emplace_back(std::in_place_type<VboInfo<T>>, std::move(name), size, std::move(data));
	}

	template <typename... Args>
	Vbo(VboInfo<Args>&& ...args)
	{
		(vbos.emplace_back(std::forward<VboInfo<Args>>(args)),...);
	}
};

template<typename T>
struct UniformInfo {
	std::variant<std::string, MaterialInfo> name;
	T value;
	UniformInfo(std::string _name, T&& _value)
		: name(std::move(_name)), value(std::forward<T>(_value)) {}
	UniformInfo(MaterialInfo _info, T&& _value)
		: name(_info), value(std::forward<T>(_value)) {}
};

struct Uniforms
{
	using UniformValue = SceneManager::UniformValue;
	using UniformKey = SceneManager::UniformKey;
	std::vector< std::pair< UniformKey , UniformValue> > uniforms;

	Uniforms() = default;
	Uniforms(const Uniforms&) = default;
	Uniforms(Uniforms&&) = default;

	template<typename T>
	Uniforms(UniformInfo<T>&& info) {
		add(std::forward<UniformInfo<T>>(info));
	}

private:
	template<typename T>
	void add(UniformInfo<T>&& info) {
		uniforms.emplace_back(
			std::move(info.name),
			UniformValue{std::forward<T>(info.value)}
		);
	}
};

template<typename T> 
UniformInfo<T> make_uniform(std::string name, T&& value) {
	return UniformInfo<T>(std::move(name), std::forward<T>(value));
}

template<typename T>
UniformInfo<T> make_uniform(MaterialInfo info, T&& value) {
	return UniformInfo<T>(info, std::forward<T>(value));
}

struct Material
{
	MaterialType mType = MaterialType::PBR;
	Uniforms uniforms{};
	/// 仅当 mType == MaterialType::Custom（或配合自定义 shader）时使用
	std::string vertShader{};
	std::string fragShader{};

	Material() = default;
	explicit Material(MaterialType t) : mType(t) {}
	Material(MaterialType t, Uniforms u) : mType(t), uniforms(std::move(u)) {}
};

struct ShaderMaterial 
{
	std::string vertShader;
	std::string fragShader;
};

/*
 * DirectionalLight: deferred via WorldChange, sync transform by Position/Rotation
 */
 
struct DirectionalLight : public WorldChange<DirectionalLight> {
	gm::vec3 color{ 1.0f, 1.0f, 1.0f };
	gm::vec3 dir{ 0.0f, -1.0f, 0.0f };
	f32 intensity{ 1.0f };
	bool shadowEnabled{ false };

	DirectionalLight() = default;
	DirectionalLight(gm::vec3 _color, gm::vec3 _dir, f32 _intensity, bool _shadow = false)
		: color(_color), dir(_dir), intensity(_intensity), shadowEnabled(_shadow) {}

	void setColor(f32 r, f32 g, f32 b) {
		auto a = markOnExit();
		color = gm::vec3{ r, g, b };
	}
	void setColor(gm::vec3 _color) {
		auto a = markOnExit();
		color = _color;
	}
	void setDir(f32 x, f32 y, f32 z) {
		auto a = markOnExit();
		dir = gm::vec3{ x, y, z };
	}
	void setDir(gm::vec3 _dir) {
		auto a = markOnExit();
		dir = _dir;
	}
	void setIntensity(f32 val) {
		auto a = markOnExit();
		intensity = val;
	}
	void setShadowEnabled(bool val) {
		auto a = markOnExit();
		shadowEnabled = val;
	}
};

/// spawn 已 Execute 之后调用：把该实体立刻挂进场景（与 basicProcessScene 同路径，避免漏一帧看不见）
void syncSceneMeshForEntityNow(gg::WorldAdmin& adm, gg::EntityID entity);

}
