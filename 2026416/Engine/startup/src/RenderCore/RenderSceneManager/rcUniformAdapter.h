#pragma once

#include "sceneManager.h"
#include "../../ff/render/shaders/uniformsLib.h"

namespace RC {

/// MaterialInfo → GLSL uniform 名（与 ShaderChunk / UniformsLib 一致）
const char* materialInfoUniformName(MaterialInfo info) noexcept;

/// 单条 RC uniform → ff::UniformHandleMap；名称与 DriverUniforms 反射的 GLSL 名一致
void appendRCHandle(
	const std::pair<SceneManager::UniformKey, SceneManager::UniformValue>& entry,
	ff::UniformHandleMap& out);

/// 批量写入 ShaderMaterial / 自定义管线用的 UniformHandleMap
void fillUniformHandleMapFromRC(
	const std::vector<std::pair<SceneManager::UniformKey, SceneManager::UniformValue>>& src,
	ff::UniformHandleMap& out);

} // namespace RC
