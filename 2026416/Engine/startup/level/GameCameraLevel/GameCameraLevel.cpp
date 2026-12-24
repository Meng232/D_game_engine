#include "GameCameraLevel.hpp"

#include "../TwoLevel/TwoLevel.hpp"
#include "../../src/component/basisComponent.h"
#include "../../src/globalAllocation/levelBase/mixin/virtualViewMixin.hpp"
#include "gameCore.h"

#include <cmath>
#include <level/TestMapLoadLevel/TestMapLoadLevel.hpp>

void GameCameraLevel::init(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)cmd;
	(void)adm;
	mSmoothedBaseDistance = mCameraDistanceBase;
	mSmoothedBoostPull = 0.0f;
	mSmoothedHeightAbove = mCameraHeightBase;
	mSmoothedBoostUnit = 0.0f;
}

void GameCameraLevel::update(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)cmd;
	if (TestMapLoadLevel::isGameVictory()) {
		(void)adm;
		return;
	}
#if !FF_USE_GAME_CAMERA
	(void)adm;
	return;
#else
	gg::EntityID* pA = TwoLevel::entityPtr("heroOne");
	if (!pA || !*pA) return;
	const gg::EntityID a = *pA;
	if (!adm.querier->isHasComponent<Position>(a)) return;
	auto* posA = adm.querier->getComponent<Position>(a);

	const gm::vec3 heroAPos = posA->getPosition();
	gm::vec3 lookTarget = heroAPos;
	f32 heroGapXZ = 0.0f;
	if (gg::EntityID* pB = TwoLevel::entityPtr("heroTwo"); pB && *pB) {
		if (adm.querier->isHasComponent<Position>(*pB)) {
			auto* posB = adm.querier->getComponent<Position>(*pB);
			const gm::vec3 heroBPos = posB->getPosition();
			lookTarget[0] = (heroAPos[0] + heroBPos[0]) * 0.5f;
			lookTarget[1] = (heroAPos[1] + heroBPos[1]) * 0.5f;
			lookTarget[2] = (heroAPos[2] + heroBPos[2]) * 0.5f;
			const f32 dx = heroBPos[0] - heroAPos[0];
			const f32 dz = heroBPos[2] - heroAPos[2];
			heroGapXZ = std::sqrt(dx * dx + dz * dz);
		}
	}

	const f32 targetBaseDist = mCameraDistanceBase + heroGapXZ * mHeroGapDistanceCoeff;
	const f32 targetHeightAbove = mCameraHeightBase + heroGapXZ * mCameraHeightGapCoeff;

	const bool p1Boost = mKeyboardState.test(static_cast<size_t>(gi::GameKey::Space));
	const bool p2Boost = mKeyboardState.test(static_cast<size_t>(gi::GameKey::Enter));
	f32 desiredBoostPull = 0.0f;
	if (p1Boost && p2Boost)
		desiredBoostPull = mCameraBoostPullMaxBoth;
	else if (p1Boost || p2Boost)
		desiredBoostPull = mCameraBoostPullMaxOne;

	const f32 desiredBoostUnit = (p1Boost || p2Boost) ? 1.0f : 0.0f;

	const f64 dt = getLastFrameTime();
	if (dt > 0.0) {
		const f32 dtF = static_cast<f32>(dt);
		if (mCameraBlendTimeCoeff > 1e-5f) {
			const f32 tau = mCameraBlendTimeCoeff;
			const f32 alpha = 1.0f - std::exp(-dtF / tau);
			mSmoothedBaseDistance += (targetBaseDist - mSmoothedBaseDistance) * alpha;
			mSmoothedHeightAbove += (targetHeightAbove - mSmoothedHeightAbove) * alpha;
		} else {
			mSmoothedBaseDistance = targetBaseDist;
			mSmoothedHeightAbove = targetHeightAbove;
		}
		const f32 tauPull = (mCameraBoostPullTau > 1e-5f) ? mCameraBoostPullTau : 1e-5f;
		const f32 alphaPull = 1.0f - std::exp(-dtF / tauPull);
		mSmoothedBoostPull += (desiredBoostPull - mSmoothedBoostPull) * alphaPull;
		mSmoothedBoostUnit += (desiredBoostUnit - mSmoothedBoostUnit) * alphaPull;
	} else {
		mSmoothedBaseDistance = targetBaseDist;
		mSmoothedHeightAbove = targetHeightAbove;
		mSmoothedBoostPull = desiredBoostPull;
		mSmoothedBoostUnit = desiredBoostUnit;
	}

	const f32 boostLift = mSmoothedBoostUnit * mCameraBoostLift;
	const f32 boostBack = mSmoothedBoostUnit * mCameraBoostExtraBack;
	const f32 followDist = mSmoothedBaseDistance + mSmoothedBoostPull + boostBack;

	// 与中点同 X；沿世界 −Z 后退、抬高；lookAt 中点 → 视线沿 +Z（与角色默认朝 +Z 一致）
	gm::vec3 lookAtPt = lookTarget;
	lookAtPt[1] += 2.5f;
	// 基础在原先 +1.0f 上再整体抬高 1；加速时再叠 mCameraBoostLift（由 mSmoothedBoostUnit 平滑）
	const gm::vec3 cam{ lookTarget[0], lookTarget[1] + mSmoothedHeightAbove + 2.0f + boostLift, lookTarget[2] - followDist };
	RC::VirtualView::setPosition(FF_MAIN_VIEWPORT_CAMERA_NAME, cam);
	RC::VirtualView::lookAt(FF_MAIN_VIEWPORT_CAMERA_NAME, lookAtPt);
#endif
}
