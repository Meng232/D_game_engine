#pragma once
/*
 * ScriptedLevelMixin<T>：Level 继承后获得 JS 脚本能力。
 * 用户在 init/update/destroy 中自主决定调用时机，传入 cmd、adm 即可。
 *
 * 用法：
 *   class GameLevel : public LevelBase, public ScriptedLevelMixin<GameLevel>("levels/startGame.js"), ... {
 *     void init(cmd, adm) override {
 *       // C++ 逻辑...
 *       doScriptInit(cmd, adm);
 *       // 可继续 C++ 逻辑...
 *     }
 *     void update(cmd, adm) override {
 *       doScriptUpdate(cmd, adm);
 *     }
 *     void destroy(cmd, adm) override {
 *       doScriptDestroy(cmd, adm);
 *     }
 *   };
 */
#include "../levelBase.hpp"
#include "script/src/scriptRunner.hpp"
#include "script/src/bindings.hpp"
#include <string>
#include <cstdio>

namespace script {

template <typename T>
class ScriptedLevelMixin {
public:
	explicit ScriptedLevelMixin(std::string path) : mScriptPath(std::move(path)) {}

	void doScriptInit(gg::Commands& cmd, gg::WorldAdmin& adm) {
		if (!mRunner.load(mScriptPath)) return;
		script::setupScriptContext(mRunner.getScriptVM(), &cmd, &adm, toLevelBase());
		mRunner.callInit();
	}

	void doScriptUpdate(gg::Commands& cmd, gg::WorldAdmin& adm) {
		if (mRunner.maybeReload())
			script::setupScriptContext(mRunner.getScriptVM(), &cmd, &adm, toLevelBase());
		if (!mRunner.getScriptVM()) return;
		script::setupScriptContext(mRunner.getScriptVM(), &cmd, &adm, toLevelBase());
		mRunner.callUpdate();
	}

	void doScriptDestroy(gg::Commands& cmd, gg::WorldAdmin& adm) {
		if (mRunner.getScriptVM()) {
			script::setupScriptContext(mRunner.getScriptVM(), &cmd, &adm, toLevelBase());
			mRunner.callDestroy();
		}
		mRunner.reset();
	}

private:
	LevelBase* toLevelBase() { return static_cast<LevelBase*>(static_cast<T*>(this)); }

	script::ScriptRunner mRunner;
	std::string mScriptPath;
};

} // namespace script
