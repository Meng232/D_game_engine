#pragma once

#include "gameCore.h"
#include "../../src/component/sceneSystem.h"
#include "../../src/RenderCore/renderCore.h"
#include <string>

/// MapLevel 侧场景实体生成（实现在 mapLevelScene.cpp）
namespace map_level_scene {

extern gg::EntityID mDirectionalLightId;

gg::EntityID spawnDirectionalLight(gg::Commands& cmd);

/// 沿 +Z 铺排：偶奇交替 path/scale/offset；offset 为相对 (lineX, 0, 轨道Z) 的平移。循环时与实体同步旋转 offset 队列。
void spawnLoopingStreetHouses(gg::Commands& cmd,
	f32 spacingZ, f32 lineX, f32 startZ, int poolCount,
	const std::string& pathA, const std::string& pathB,
	const gm::vec3& scaleA, const gm::vec3& scaleB,
	const gm::vec3& offsetA, const gm::vec3& offsetB);

/// 用跟踪实体（默认 TwoLevel::entity("heroOne")）的 Z：超过队首整格间距则把队首挪到队尾坐标 +spacing。
void updateLoopingStreetHouses(gg::WorldAdmin& adm,
	const std::string& trackerName = "heroOne");

} // namespace map_level_scene
