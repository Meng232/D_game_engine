#pragma once
/*
 * bindings：脚本绑定的公共接口，与具体脚本语言解耦。
 *
 * 设计：
 *   - ScriptVM：脚本虚拟机句柄（JS 时为 duk_hthread*，Lua 时为 lua_State*）
 *   - setupScriptContext：在当前虚拟机中创建全局 ctx 对象，挂载引擎 API
 *
 * 实现：
 *   - bindings.cpp：Duktape/JS 实现，编译时选此文件
 *   - bindings_lua.cpp（未来）：Lua 实现，换文件即可切换语言
 *
 * ctx 对象包含：
 *   spawnEntity, addComponent, vv.{create,setSkybox,rotateLocal},
 *   print, getDeltaTime, activateOverlay, getPickedEntity,
 *   getLevelState, setLevelState, LevelState, level
 * 具体业务绑定（如 updateAnimationTime）由各实现按需补充。
 */
namespace gg { class Commands; class WorldAdmin; }
class LevelBase;

namespace script {

/// 脚本虚拟机句柄，实现层内部强转为具体类型（duk_hthread* / lua_State*）
using ScriptVM = void*;

/// 在当前虚拟机中创建 ctx 对象并注册为全局变量，供脚本的 init/update/destroy 使用
void setupScriptContext(ScriptVM vm, gg::Commands* cmd, gg::WorldAdmin* adm, LevelBase* level);

} // namespace script
