#pragma once
/*
 * ScriptEngine：对 Duktape 的封装。
 * - load(path)：从文件加载 js，编译并执行，得到全局函数（init/update/destroy）
 * - call(fnName)：调用指定函数，传入 ctx 作为参数
 * - getContext()：返回 Duktape 上下文，供 bindings 挂载 ctx
 */
#include <string>

struct duk_hthread;

namespace script {

class ScriptEngine {
public:
	ScriptEngine() = default;
	~ScriptEngine();

	bool load(const std::string& path);
	bool call(const char* fnName);
	void reset();

	duk_hthread* getContext() { return mCtx; }
	const char* getLastError() const { return mLastError.c_str(); }
	bool hasFunction(const char* fnName) const;

private:
	duk_hthread* mCtx{ nullptr };
	std::string mLastError;
	std::string mScriptPath;
};

} // namespace script
