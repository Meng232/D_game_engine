#include "shaderInclude.h"

#include <cstddef>
#include <fstream>
#include <sstream>

namespace ff {

namespace {

struct VisitingPop {
	std::unordered_set<std::string>& set;
	std::string key;
	~VisitingPop() {
		if (!key.empty())
			set.erase(key);
	}
};

static void trimRightCr(std::string& s) {
	while (!s.empty() && (s.back() == '\r' || s.back() == '\n'))
		s.pop_back();
}

static std::string_view trimLeftSv(std::string_view sv) {
	std::size_t i = 0;
	while (i < sv.size() && (sv[i] == ' ' || sv[i] == '\t'))
		++i;
	return sv.substr(i);
}

static std::filesystem::path normalizeExisting(const std::filesystem::path& p, std::error_code& ec) {
	ec.clear();
	std::filesystem::path out = std::filesystem::weakly_canonical(p, ec);
	if (ec)
		return std::filesystem::absolute(p, ec);
	return out;
}

} // namespace

bool ShaderIncludeLoader::readWholeFile(const std::filesystem::path& path, std::string& out, std::string* err) {
	out.clear();
	std::ifstream ifs(path, std::ios::binary);
	if (!ifs) {
		if (err)
			*err = "readWholeFile: cannot open \"" + path.string() + '"';
		return false;
	}
	std::ostringstream oss;
	oss << ifs.rdbuf();
	out = oss.str();
	return true;
}

bool ShaderIncludeLoader::parseIncludeDirective(std::string_view line, std::string& includePath, bool* angleBrackets) {
	std::string lineBuf(line);
	trimRightCr(lineBuf);
	std::string_view t = trimLeftSv(lineBuf);

	if (t.size() < 8)
		return false;
	if (t.compare(0, 2, "//") == 0)
		return false;
	if (t.compare(0, 8, "#include") != 0)
		return false;

	std::size_t i = 8;
	while (i < t.size() && (t[i] == ' ' || t[i] == '\t'))
		++i;
	if (i >= t.size())
		return false;

	if (t[i] == '"') {
		const std::size_t end = t.find('"', i + 1);
		if (end == std::string_view::npos)
			return false;
		includePath = std::string(t.substr(i + 1, end - i - 1));
		if (angleBrackets)
			*angleBrackets = false;
		return !includePath.empty();
	}
	if (t[i] == '<') {
		const std::size_t end = t.find('>', i + 1);
		if (end == std::string_view::npos)
			return false;
		includePath = std::string(t.substr(i + 1, end - i - 1));
		if (angleBrackets)
			*angleBrackets = true;
		return !includePath.empty();
	}
	return false;
}

std::filesystem::path ShaderIncludeLoader::resolveIncludePath(const std::filesystem::path& parentDir,
	const std::string& includePath, std::string* err) {
	std::filesystem::path inc(includePath);
	if (inc.is_absolute())
		return inc;
	std::filesystem::path combined = parentDir / inc;
	std::error_code ec;
	auto norm = normalizeExisting(combined, ec);
	if (ec) {
		if (err)
			*err = "resolveIncludePath: invalid path \"" + combined.string() + '"';
		return {};
	}
	return norm;
}

bool ShaderIncludeLoader::expandRecursive(const std::filesystem::path& absoluteFilePath, std::string& out,
	std::unordered_set<std::string>& visiting, std::string* err, int maxDepth, int depth) {
	if (depth > maxDepth) {
		if (err)
			*err = "include max depth exceeded (" + std::to_string(maxDepth) + ") at \"" + absoluteFilePath.string() + '"';
		return false;
	}

	std::error_code ec;
	const std::filesystem::path canon = normalizeExisting(absoluteFilePath, ec);
	const std::string key = ec ? std::filesystem::absolute(absoluteFilePath, ec).string() : canon.string();

	if (!visiting.insert(key).second) {
		if (err)
			*err = "circular #include involving \"" + absoluteFilePath.string() + '"';
		return false;
	}

	VisitingPop guard{ visiting, key };

	std::string fileText;
	if (!readWholeFile(absoluteFilePath, fileText, err))
		return false;

	const std::filesystem::path parentDir = absoluteFilePath.parent_path();

	std::istringstream stream(fileText);
	std::string line;
	while (std::getline(stream, line)) {
		std::string incPath;
		bool angle = false;
		if (parseIncludeDirective(line, incPath, &angle)) {
			(void)angle;
			const std::filesystem::path target = resolveIncludePath(parentDir, incPath, err);
			if (target.empty())
				return false;
			std::string block;
			if (!expandRecursive(target, block, visiting, err, maxDepth, depth + 1))
				return false;
			out += block;
			continue;
		}
		out += line;
		out += '\n';
	}
	return true;
}

bool ShaderIncludeLoader::loadWithIncludes(const std::filesystem::path& entryPath, std::string& out,
	std::string* err, int maxDepth) {
	out.clear();
	std::error_code ec;
	const std::filesystem::path absEntry = std::filesystem::absolute(entryPath, ec);
	if (ec) {
		if (err)
			*err = "loadWithIncludes: invalid entry path";
		return false;
	}
	std::unordered_set<std::string> visiting;
	return expandRecursive(absEntry, out, visiting, err, maxDepth, 0);
}

} // namespace ff
