#include "rcUniformAdapter.h"

#include "../../ff/loader/textureLoader.h"

#include <glm/glm.hpp>
#include <optional>
#include <regex>
#include <vector>

namespace RC {

const char* materialInfoUniformName(MaterialInfo info) noexcept {
	switch (info) {
	case MaterialInfo::DiffuseMap:
		return "diffuseMap";
	case MaterialInfo::NormulMap:
		return "normalMap";
	case MaterialInfo::Option:
	default:
		return "";
	}
}

/// 与 DriverUniforms 一致的标识符 token：`(\\w+)`（见 driverUniforms.cpp 对 active uniform 名的解析）
static const char* kIdentSegPattern = R"(^(\w+)(?:\[(\d+)\])?$)";

static std::vector<std::string> splitByDot(const std::string& s) {
	std::vector<std::string> parts;
	std::string cur;
	for (char c : s) {
		if (c == '.') {
			if (!cur.empty())
				parts.push_back(std::move(cur));
			cur.clear();
		} else
			cur += c;
	}
	if (!cur.empty())
		parts.push_back(std::move(cur));
	return parts;
}

static bool parsePathSegment(const std::string& seg, std::string& id, std::optional<int>& index) {
	static const std::regex re(kIdentSegPattern);
	std::smatch m;
	if (!std::regex_match(seg, m, re))
		return false;
	id = m[1].str();
	if (m[2].matched)
		index = std::stoi(m[2].str());
	else
		index.reset();
	return true;
}

static ff::UniformUnitMap& anyToUniformUnitMap(std::any& slot) {
	if (!slot.has_value())
		slot = ff::UniformUnitMap{};
	try {
		return std::any_cast<ff::UniformUnitMap&>(slot);
	} catch (...) {
		slot = ff::UniformUnitMap{};
		return std::any_cast<ff::UniformUnitMap&>(slot);
	}
}

static bool pathLooksNested(const std::string& name) {
	return name.find_first_of(".[") != std::string::npos;
}

/// 将 `struct[0].aaa.bbb` 等与 StructuredUniform::setValue 期望的 UniformUnitMap 树对齐（数组下标为字符串 "0".."n"）
static void mergeNestedUniformPath(ff::UniformHandleMap& out, const std::string& fullPath, std::any value) {
	const auto parts = splitByDot(fullPath);
	if (parts.empty())
		return;

	std::string rootId;
	std::optional<int> rootIndex;
	if (!parsePathSegment(parts[0], rootId, rootIndex))
		return;

	ff::UniformHandle& root = out[rootId];
	root.mNeedsUpdate = true;

	if (parts.size() == 1 && !rootIndex.has_value()) {
		root.mValue = std::move(value);
		return;
	}

	if (parts.size() == 1 && rootIndex.has_value()) {
		ff::UniformUnitMap& rm = anyToUniformUnitMap(root.mValue);
		rm[std::to_string(*rootIndex)] = std::move(value);
		return;
	}

	std::any* cursor = &root.mValue;
	if (rootIndex.has_value()) {
		ff::UniformUnitMap& rm = anyToUniformUnitMap(*cursor);
		cursor = &rm[std::to_string(*rootIndex)];
	}

	for (size_t i = 1; i < parts.size(); ++i) {
		std::string fieldId;
		std::optional<int> arrIdx;
		if (!parsePathSegment(parts[i], fieldId, arrIdx))
			return;

		ff::UniformUnitMap& m = anyToUniformUnitMap(*cursor);
		const bool isLast = (i + 1 == parts.size());

		if (isLast) {
			if (arrIdx.has_value()) {
				ff::UniformUnitMap& inner = anyToUniformUnitMap(m[fieldId]);
				inner[std::to_string(*arrIdx)] = std::move(value);
			} else
				m[fieldId] = std::move(value);
			return;
		}

		if (arrIdx.has_value()) {
			std::any& innerSlot = m[fieldId];
			ff::UniformUnitMap& innerMap = anyToUniformUnitMap(innerSlot);
			cursor = &innerMap[std::to_string(*arrIdx)];
		} else
			cursor = &m[fieldId];
	}
}

static void setHandle(ff::UniformHandleMap& out, const std::string& name, std::any value) {
	auto& h = out[name];
	h.mValue = std::move(value);
	h.mNeedsUpdate = true;
}

static std::any uniformValueToAny(const SceneManager::UniformValue& v) {
	return std::visit([](auto&& alt) -> std::any {
		using T = std::decay_t<decltype(alt)>;
		if constexpr (std::is_same_v<T, float>)
			return alt;
		if constexpr (std::is_same_v<T, int>)
			return alt;
		if constexpr (std::is_same_v<T, bool>)
			return alt;
		if constexpr (std::is_same_v<T, std::string>)
			return alt;
		if constexpr (std::is_same_v<T, std::array<float, 2>>)
			return glm::vec2(alt[0], alt[1]);
		if constexpr (std::is_same_v<T, std::array<float, 3>>)
			return glm::vec3(alt[0], alt[1], alt[2]);
		if constexpr (std::is_same_v<T, std::array<float, 4>>)
			return glm::vec4(alt[0], alt[1], alt[2], alt[3]);
		if constexpr (std::is_same_v<T, std::array<int, 2>>)
			return glm::ivec2(alt[0], alt[1]);
		if constexpr (std::is_same_v<T, std::array<int, 3>>)
			return glm::ivec3(alt[0], alt[1], alt[2]);
		if constexpr (std::is_same_v<T, std::array<bool, 2>>)
			return glm::bvec2(alt[0], alt[1]);
		if constexpr (std::is_same_v<T, std::array<bool, 3>>)
			return glm::bvec3(alt[0], alt[1], alt[2]);
		if constexpr (std::is_same_v<T, std::array<float, 16>>)
			return glm::mat4(
				alt[0], alt[1], alt[2], alt[3],
				alt[4], alt[5], alt[6], alt[7],
				alt[8], alt[9], alt[10], alt[11],
				alt[12], alt[13], alt[14], alt[15]);
		if constexpr (std::is_same_v<T, Core::TextureInfo::Ptr>) {
			return alt && alt->getTexture() ? std::any(alt->getTexture()) : std::any{};
		}
		return {};
	}, v);
}

void appendRCHandle(
	const std::pair<SceneManager::UniformKey, SceneManager::UniformValue>& entry,
	ff::UniformHandleMap& out) {
	const auto& key = entry.first;
	const auto& val = entry.second;

	if (std::holds_alternative<std::string>(key)) {
		const std::string& name = std::get<std::string>(key);
		if (name.empty())
			return;

		std::any leaf;
		if (std::holds_alternative<Core::TextureInfo::Ptr>(val)) {
			const auto& tip = std::get<Core::TextureInfo::Ptr>(val);
			if (!tip || !tip->getTexture())
				return;
			leaf = tip->getTexture();
		} else if (std::holds_alternative<std::string>(val))
			leaf = std::get<std::string>(val);
		else {
			leaf = uniformValueToAny(val);
			if (!leaf.has_value())
				return;
		}

		if (pathLooksNested(name))
			mergeNestedUniformPath(out, name, std::move(leaf));
		else
			setHandle(out, name, std::move(leaf));
		return;
	}

	if (!std::holds_alternative<MaterialInfo>(key))
		return;

	const MaterialInfo mi = std::get<MaterialInfo>(key);
	const char* uname = materialInfoUniformName(mi);
	if (!uname || uname[0] == '\0')
		return;
	const std::string nameStr(uname);

	if (std::holds_alternative<std::string>(val)) {
		ff::Texture::Ptr tex = ff::TextureLoader::load(std::get<std::string>(val));
		if (tex)
			setHandle(out, nameStr, std::any(tex));
		return;
	}
	if (std::holds_alternative<Core::TextureInfo::Ptr>(val)) {
		const auto& tip = std::get<Core::TextureInfo::Ptr>(val);
		if (tip && tip->getTexture())
			setHandle(out, nameStr, std::any(tip->getTexture()));
	}
}

void fillUniformHandleMapFromRC(
	const std::vector<std::pair<SceneManager::UniformKey, SceneManager::UniformValue>>& src,
	ff::UniformHandleMap& out) {
	for (const auto& e : src)
		appendRCHandle(e, out);
}

} // namespace RC
