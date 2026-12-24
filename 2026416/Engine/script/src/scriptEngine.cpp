/*
 * ScriptEngine 实现：用 Duktape C API 加载 js、编译、调用函数。
 * Duktape 是轻量级 ECMAScript 引擎，这里用 duk_create_heap、duk_pcompile、duk_pcall 等。
 */
#include "scriptEngine.hpp"
#include <duktape.h>
#include <fstream>
#include <sstream>
#include <cstring>

namespace script {

ScriptEngine::~ScriptEngine() {
	reset();
}

// 销毁 Duktape 堆，释放脚本上下文
void ScriptEngine::reset() {
	if (mCtx) {
		duk_destroy_heap(mCtx);
		mCtx = nullptr;
	}
	mLastError.clear();
}

// 读文件、创建 Duktape 堆、编译并执行（相当于 eval），脚本中的函数会挂到全局
bool ScriptEngine::load(const std::string& path) {
	reset();
	mCtx = duk_create_heap_default();
	if (!mCtx) {
		mLastError = "Failed to create Duktape heap";
		return false;
	}

	std::ifstream f(path);
	if (!f) {
		mLastError = "Cannot open script: ";
		mLastError += path;
		reset();
		return false;
	}
	std::stringstream ss;
	ss << f.rdbuf();
	std::string src = ss.str();
	f.close();

	duk_push_string(mCtx, path.c_str());
	// DUK_COMPILE_EVAL：当作表达式/脚本执行，init/update 等会变成全局函数
	if (duk_pcompile_string_filename(mCtx, DUK_COMPILE_EVAL, src.c_str()) != 0) {
		mLastError = duk_safe_to_string(mCtx, -1);
		duk_pop(mCtx);
		reset();
		return false;
	}
	if (duk_pcall(mCtx, 0) != 0) {
		mLastError = duk_safe_to_string(mCtx, -1);
		duk_pop(mCtx);
		reset();
		return false;
	}
	duk_pop(mCtx);
	mScriptPath = path;
	return true;
}

// 检查脚本中是否有指定名称的全局函数
bool ScriptEngine::hasFunction(const char* fnName) const {
	if (!mCtx) return false;
	duk_push_global_object(mCtx);
	duk_get_prop_string(mCtx, -1, fnName);
	bool has = duk_is_function(mCtx, -1);
	duk_pop_2(mCtx);
	return has;
}

// 调用脚本中的 fnName(ctx)，ctx 从全局对象 "ctx" 取得
bool ScriptEngine::call(const char* fnName) {
	if (!mCtx) {
		mLastError = "No script loaded";
		return false;
	}
	duk_push_global_object(mCtx);
	if (duk_get_prop_string(mCtx, -1, fnName) == 0 || !duk_is_function(mCtx, -1)) {
		duk_pop_2(mCtx);
		mLastError = "Script has no function: ";
		mLastError += fnName;
		return false;
	}
	duk_remove(mCtx, -2);
	duk_push_global_object(mCtx);
	// call 时把 ctx 作为第一个参数传入
	if (duk_get_prop_string(mCtx, -1, "ctx") == 0) {
		duk_pop(mCtx);
		mLastError = "Script context 'ctx' not found";
		return false;
	}
	duk_remove(mCtx, -2);
	if (duk_pcall(mCtx, 1) != 0) {
		mLastError = duk_safe_to_string(mCtx, -1);
		duk_pop(mCtx);
		return false;
	}
	duk_pop(mCtx);
	return true;
}

} // namespace script
