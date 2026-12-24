#pragma once
#include "gameCore.h"
#include "../RenderCore/renderCore.h"
#include "../RenderCore/RenderSceneManager/sceneManager.h"
#include "../component/basisComponent.h"
#include "../component/sceneSystem.h"
#include <string>
#include <algorithm>
#include <cctype>

namespace RC {

	/// 判断路径是否为 2D 纹理（.png 或 .jpg），用于触发 overlay 平面渲染
	inline bool is2DTexturePath(const std::string& path) {
		if (path.size() < 4) return false;
		auto lower = path;
		std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return std::tolower(c); });
		std::string suf4 = lower.substr(lower.size() - 4);
		if (suf4 == ".png" || suf4 == ".jpg") return true;
		if (path.size() >= 5) {
			std::string suf5 = lower.substr(lower.size() - 5);
			if (suf5 == ".jpeg") return true;
		}
		return false;
	}

	/// 在 overlay 上创建朝向屏幕的平面并显示纹理，伪造 2D UI
	inline bool createOverlayPlane2D(gg::EntityID entityId, const std::string& texPath,
		std::optional<Core::SceneInfo::Ptr> sceneOverride,
		f32 x, f32 y, f32 z, f32 width = 1.0f, f32 height = 1.0f, bool transparent = true);

	/// 尝试将 MeshPath 当作 2D 纹理处理：若是 .png/.jpg 则创建 overlay 平面并返回 true，否则返回 false
	/// 供 sceneSystem 调用，引擎改动时只需改此文件
	inline bool tryProcessMeshPathAs2DOverlay(gg::Querier* q, gg::EntityID entity,
		const std::string& path, std::optional<Core::SceneInfo::Ptr> sceneOverride)
	{
		if (!is2DTexturePath(path)) return false;
		f32 x = 0.0f, y = 0.0f, z = 0.0f;
		if (q && q->isHasComponent<Position>(entity)) {
			auto p = q->getComponent<Position>(entity)->getPosition();
			x = p[0]; y = p[1]; z = p[2];
		}
		f32 w = 1.0f, h = 1.0f;
		if (q && q->isHasComponent<OverlayPlaneExtent>(entity)) {
			auto* ex = q->getComponent<OverlayPlaneExtent>(entity);
			if (ex->width > 0.0f) w = ex->width;
			if (ex->height > 0.0f) h = ex->height;
		}
		bool transparent = true;
		if (q && q->isHasComponent<OverlayPlaneOpaque>(entity))
			transparent = false;
		return createOverlayPlane2D(entity, path, sceneOverride, x, y, z, w, h, transparent);
	}

	inline bool createOverlayPlane2D(gg::EntityID entityId, const std::string& texPath,
		std::optional<Core::SceneInfo::Ptr> sceneOverride,
		f32 x, f32 y, f32 z, f32 width, f32 height, bool transparent)
	{
		auto sm = RenderCore::getInstance()->getSceneManager();
		if (!sm)
			return false;
		if (!sceneOverride || !sceneOverride.value())
			return false;
		return sm->create2DPlaneWithTexture(texPath, entityId, x, y, z, width, height, sceneOverride, transparent);
	}
}
