#include "ChainDropReactive.hpp"

#include "../TwoLevel/TwoLevel.hpp"
#include "../Component/Phycically/PhysicsAabb.hpp"
#include "../../../gg/ecs/querier.hpp"
#include "../../src/component/basisComponent.h"
#include "../../src/component/sceneSystem.h"
#include "../../../ff/tools/timer.h"

#include <cmath>

namespace {

inline void world_aabb_from_offsets(const gm::vec3& pos, const PhysicsAabb& a, gm::vec3& outMin, gm::vec3& outMax) {
	outMin[0] = pos[0] + a.min[0];
	outMin[1] = pos[1] + a.min[1];
	outMin[2] = pos[2] + a.min[2];
	outMax[0] = pos[0] + a.max[0];
	outMax[1] = pos[1] + a.max[1];
	outMax[2] = pos[2] + a.max[2];
}

inline bool aabb_intersects_xyz(const gm::vec3& minA, const gm::vec3& maxA, const gm::vec3& minB, const gm::vec3& maxB) {
	return maxA[0] >= minB[0] && maxB[0] >= minA[0] && maxA[1] >= minB[1] && maxB[1] >= minA[1] && maxA[2] >= minB[2]
		&& maxB[2] >= minA[2];
}

inline bool hero_overlaps_chain(gg::Querier* q, gg::EntityID hero, const gm::vec3& cMin, const gm::vec3& cMax) {
	if (!hero || !q->isHasComponent<PhysicsAabb>(hero) || !q->isHasComponent<Position>(hero))
		return false;
	const gm::vec3 ph = q->getComponent<Position>(hero)->getPosition();
	const PhysicsAabb* ah = q->getComponent<PhysicsAabb>(hero);
	gm::vec3 hMin{}, hMax{};
	world_aabb_from_offsets(ph, *ah, hMin, hMax);
	return aabb_intersects_xyz(cMin, cMax, hMin, hMax);
}

} // namespace

void updateTestMapChainDropEntities(gg::WorldAdmin& adm) {
	auto* q = adm.querier;
	if (!q)
		return;

	f32 dt = static_cast<f32>(TimerManager::getInstance()->getLastFrameTime());
	if (!std::isfinite(dt) || dt <= 0.0f)
		dt = 0.0f;
	else if (dt > 0.1f)
		dt = 0.1f;

	const gg::EntityID h1 = TwoLevel::entity("heroOne");
	const gg::EntityID h2 = TwoLevel::entity("heroTwo");

	for (gg::EntityID e : q->Query<With<ChainDropReactive, PhysicsAabb, Position, RC::RenderObject>>()) {
		if (!q->isHasComponent<ChainDropReactive>(e) || !q->isHasComponent<Position>(e) || !q->isHasComponent<PhysicsAabb>(e))
			continue;
		auto* chain = q->getComponent<ChainDropReactive>(e);
		auto* pos = q->getComponent<Position>(e);
		auto* aabb = q->getComponent<PhysicsAabb>(e);
		if (!chain || !pos || !aabb)
			continue;

		gm::vec3 p = pos->getPosition();
		gm::vec3 wMin{}, wMax{};
		world_aabb_from_offsets(p, *aabb, wMin, wMax);

		if (!chain->triggered) {
			if (hero_overlaps_chain(q, h1, wMin, wMax) || hero_overlaps_chain(q, h2, wMin, wMax))
				chain->setTriggered(true);
			continue;
		}

		const f32 speed = (chain->dropSpeed > 0.0f) ? chain->dropSpeed : 0.0f;
		f32 ny = p[1] - speed * dt;
		if (ny < chain->minWorldY)
			ny = chain->minWorldY;
		if (ny < p[1])
			pos->setPosition(p[0], ny, p[2]);
	}
}

void ff_pin_chain_drop_reactive_tu() {}
