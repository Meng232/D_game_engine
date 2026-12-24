/*
 * ScriptRunner：封装 load、call、热重载。
 * 触发方式 1：控制台输入 reload 或 r
 * 触发方式 2：脚本同目录的 脚本名.reload 写入 true
 */
#include "scriptRunner.hpp"
#include <atomic>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>

namespace script {

static std::atomic<bool> g_reloadRequested{ false };

static void stdinReloadThread() {
	std::string line;
	while (std::getline(std::cin, line)) {
		size_t s = line.find_first_not_of(" \t\r\n");
		size_t e = line.find_last_not_of(" \t\r\n");
		if (s == std::string::npos || e == std::string::npos) continue;
		std::string cmd = line.substr(s, e - s + 1);
		if (cmd == "reload" || cmd == "r") {
			g_reloadRequested = true;
			fprintf(stderr, "[ScriptRunner] reload requested (type 'reload' or 'r' in console)\n");
		}
	}
}

static void ensureStdinThread() {
	static std::once_flag once;
	std::call_once(once, []() {
		std::thread t(stdinReloadThread);
		t.detach();
	});
}

static bool checkReloadTrigger(const std::string& scriptPath) {
	ensureStdinThread();
	if (g_reloadRequested.exchange(false)) return true;
	std::string triggerPath = scriptPath + ".reload";
	std::ifstream f(triggerPath);
	if (!f) return false;
	std::string line;
	std::getline(f, line);
	f.close();
	size_t s = line.find_first_not_of(" \t\r\n");
	size_t e = line.find_last_not_of(" \t\r\n");
	if (s == std::string::npos || e == std::string::npos) return false;
	if (line.substr(s, e - s + 1) != "true") return false;
	std::ofstream(triggerPath, std::ios::trunc);
	return true;
}

bool ScriptRunner::load(const std::string& path) {
	mScriptPath = path;
	if (!mEngine.load(path)) {
		fprintf(stderr, "[ScriptRunner] load failed: %s\n", mEngine.getLastError());
		return false;
	}
	return true;
}

void ScriptRunner::callInit() {
	if (mEngine.hasFunction("init") && !mEngine.call("init"))
		fprintf(stderr, "[ScriptRunner] init failed: %s\n", mEngine.getLastError());
}

void ScriptRunner::callUpdate() {
	if (mEngine.hasFunction("update") && !mEngine.call("update"))
		fprintf(stderr, "[ScriptRunner] update failed: %s\n", mEngine.getLastError());
}

void ScriptRunner::callDestroy() {
	if (mEngine.getContext() && mEngine.hasFunction("destroy"))
		mEngine.call("destroy");
}

bool ScriptRunner::maybeReload() {
	if (!checkReloadTrigger(mScriptPath)) return false;
	fprintf(stderr, "[ScriptRunner] hot-reload triggered\n");
	mEngine.reset();
	if (!mEngine.load(mScriptPath)) {
		fprintf(stderr, "[ScriptRunner] hot-reload failed: %s\n", mEngine.getLastError());
		return false;
	}
	return true;
}

void ScriptRunner::reset() {
	mEngine.reset();
}

} // namespace script
