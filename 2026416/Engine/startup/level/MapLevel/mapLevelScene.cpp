#include "mapLevelScene.hpp"

#include "gameCore.h"
#include "../TwoLevel/TwoLevel.hpp"
#include "../../src/component/basisComponent.h"
#include "../../src/component/sceneSystem.h"
#include "../../src/RenderCore/renderCore.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace map_level_scene {

namespace {

std::vector<gg::EntityID> gLoopHouseIds;
std::vector<gm::vec3> gLoopHouseOffsets;
f32 gSpacingZ = 5.0f;
f32 gHouseLineX = 0.0f;

} // namespace

gg::EntityID mDirectionalLightId{};

gg::EntityID spawnDirectionalLight(gg::Commands& cmd) {
	if (mDirectionalLightId)
		return mDirectionalLightId;
	mDirectionalLightId = cmd.spawnEntity<Position, RC::RenderObject, RC::DirectionalLight>(
		Position(5.0f, 10.0f, 5.0f),
		RC::RenderObject("game"),
		RC::DirectionalLight(gm::vec3{ 1.0f, 1.0f, 1.0f }, gm::vec3{ -0.5f, -1.0f, -0.5f }, 0.55f, true)
	);
	return mDirectionalLightId;
}

void spawnLoopingStreetHouses(gg::Commands& cmd,
	f32 spacingZ, f32 lineX, f32 startZ, int poolCount,
	const std::string& pathA, const std::string& pathB,
	const gm::vec3& scaleA, const gm::vec3& scaleB,
	const gm::vec3& offsetA, const gm::vec3& offsetB) {
	gLoopHouseIds.clear();
	gLoopHouseOffsets.clear();
	if (poolCount <= 0 || spacingZ <= 0.0f)
		return;

	gSpacingZ = spacingZ;
	gHouseLineX = lineX;

	for (int i = 0; i < poolCount; ++i) {
		const bool useA = (i % 2 == 0);
		const std::string& path = useA ? pathA : pathB;
		const gm::vec3& sc = useA ? scaleA : scaleB;
		const gm::vec3& off = useA ? offsetA : offsetB;
		const f32 trackZ = startZ + static_cast<f32>(i) * spacingZ;
		// 不要挂 RC::Material：有 Material 时会 readObject(..., true)，用单一材质盖掉 glb，贴图会丢。
		// 仅 MeshPath 时走 Assimp 的 processMaterial，与文件内贴图一致。
		gg::EntityID id = cmd.spawnEntity<Position, Rotation, Scale, RC::RenderObject, RC::MeshPath>(
			Position(lineX + off[0], off[1], trackZ + off[2]),
			Rotation(0.0f, 0.0f, 0.0f),
			Scale(sc[0], sc[1], sc[2]),
			RC::RenderObject("game"),
			RC::MeshPath(path)
		);
		gLoopHouseIds.push_back(id);
		gLoopHouseOffsets.push_back(off);
	}
}

void updateLoopingStreetHouses(gg::WorldAdmin& adm, const std::string& trackerName) {
	if (gLoopHouseIds.empty())
		return;

	auto* q = adm.querier;
	if (!q)
		return;

	gg::EntityID track = TwoLevel::entity(trackerName);
	if (!track)
		return;

	auto* pTrack = q->getComponent<Position>(track);
	if (!pTrack)
		return;
	const auto pt = pTrack->getPosition();

	auto* pHead = q->getComponent<Position>(gLoopHouseIds.front());
	if (!pHead)
		return;
	const auto headPos = pHead->getPosition();

	if (gLoopHouseOffsets.size() != gLoopHouseIds.size())
		gLoopHouseOffsets.resize(gLoopHouseIds.size(), gm::vec3{ 0.f, 0.f, 0.f });

	if (gLoopHouseIds.size() == 1u) {
		if (pt[2] > headPos[2] + gSpacingZ)
			pHead->setPosition(headPos[0], headPos[1], headPos[2] + gSpacingZ);
		return;
	}

	if (pt[2] <= headPos[2] + gSpacingZ)
		return;

	auto* pTail = q->getComponent<Position>(gLoopHouseIds.back());
	if (!pTail)
		return;
	const auto tailPos = pTail->getPosition();
	const gm::vec3& offH = gLoopHouseOffsets.front();
	const gm::vec3& offT = gLoopHouseOffsets.back();
	const f32 tailTrackZ = tailPos[2] - offT[2];
	pHead->setPosition(gHouseLineX + offH[0], offH[1], tailTrackZ + gSpacingZ + offH[2]);

	std::rotate(gLoopHouseIds.begin(), gLoopHouseIds.begin() + 1, gLoopHouseIds.end());
	std::rotate(gLoopHouseOffsets.begin(), gLoopHouseOffsets.begin() + 1, gLoopHouseOffsets.end());
}

} // namespace map_level_scene
