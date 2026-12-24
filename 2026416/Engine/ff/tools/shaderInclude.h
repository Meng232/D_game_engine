#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_set>

namespace ff {

/**
 * 文本 / GLSL 读取与 #include 展开（相对路径相对「当前被包含文件」所在目录）。
 * 支持 #include "path" 与 #include <path>；不做宏与条件编译。
 */
class ShaderIncludeLoader {
public:
	/// 整文件读入字符串（二进制模式，保留换行）。
	static bool readWholeFile(const std::filesystem::path& path, std::string& out, std::string* err = nullptr);

	/// 从入口文件加载并展开 #include，结果写入 out。含环检测与最大深度。
	static bool loadWithIncludes(const std::filesystem::path& entryPath, std::string& out,
		std::string* err = nullptr, int maxDepth = 64);

private:
	static bool expandRecursive(const std::filesystem::path& absoluteFilePath, std::string& out,
		std::unordered_set<std::string>& visiting, std::string* err, int maxDepth, int depth);
	static std::filesystem::path resolveIncludePath(const std::filesystem::path& parentDir,
		const std::string& includePath, std::string* err);
	static bool parseIncludeDirective(std::string_view line, std::string& includePath, bool* angleBrackets);
};

} // namespace ff
