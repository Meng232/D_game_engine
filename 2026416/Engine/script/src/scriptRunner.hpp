#pragma once
/*
 * ScriptRunner：供 C++ Level 调用的 JS 工具，负责加载、调用 update、热重载。
 * 用法：Level 持有一个 ScriptRunner，在 init 调 load+callInit，update 调 maybeReload+callUpdate。
 */
#include "scriptEngine.hpp"
#include "bindings.hpp"
#include <string>

class LevelBase;

namespace script {

class ScriptRunner {
public:
	// 加载 js，失败返回 false
	bool load(const std::string& path);

	// 调用 script.init(ctx)，需先 load 且 setupScriptContext 已传入正确 cmd/adm/level
	void callInit();

	// 调用 script.update(ctx)
	void callUpdate();

	// 调用 script.destroy(ctx)
	void callDestroy();

	// 若 脚本名.reload 含 true 则重载，返回是否发生了重载
	bool maybeReload();

	void reset();

	script::ScriptEngine& getEngine() { return mEngine; }
	const script::ScriptEngine& getEngine() const { return mEngine; }

	duk_hthread* getContext() { return mEngine.getContext(); }
	/// 脚本虚拟机句柄，供 setupScriptContext(vm, cmd, adm, level) 使用，换语言时只需换 bindings 实现
	script::ScriptVM getScriptVM() { return mEngine.getContext(); }

private:
	script::ScriptEngine mEngine;
	std::string mScriptPath;
};

} // namespace script
