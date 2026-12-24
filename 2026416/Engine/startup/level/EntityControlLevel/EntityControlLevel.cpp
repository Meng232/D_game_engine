#include "EntityControlLevel.hpp"

#include "../Component/Phycically/PlanarKinetics.hpp"
#include "../Component/Phycically/Speed.hpp"
#include "../PhysicsLevel/PhysicsLevel.h"
#include "../TestMapLoadLevel/TestMapLoadLevel.hpp"
#include "gameCore.h"
#include "../../src/RenderCore/renderCore.h"

#include <algorithm>
#include <cmath>
#include <string>

EntityControlLevel* EntityControlLevel::s_active = nullptr;

namespace {

static f32 boostExtraCap() {
	auto* lvl = EntityControlLevel::getActive();
	if (!lvl)
		return 0.0f;
	const f32 m = lvl->mBoostMaxSpeedMult;
	if (m <= 1.0f || lvl->mRunSpeed <= 0.0f)
		return 0.0f;
	return lvl->mRunSpeed * (m - 1.0f);
}

static f32 boostExtraFromFrac(f32 frac01) {
	const f32 maxExtra = boostExtraCap();
	if (!EntityControlLevel::getActive() || frac01 <= 0.0f || maxExtra <= 0.0f)
		return 0.0f;
	if (frac01 >= 1.0f)
		return maxExtra;
	return frac01 * maxExtra;
}

static void applyRunClipIfNeeded(gg::Querier* q, gg::EntityID hero) {
	if (!q || !hero || !q->isHasComponent<RC::AnimationState>(hero))
		return;
	auto* ast = q->getComponent<RC::AnimationState>(hero);

	const u32 curAnim = ast->mClipIndex;
	const bool allowLoco = AnimationLevel::isLocomotionClipForHero(hero, curAnim);
	if (!allowLoco)
		return;

	if (ast->mClipIndex == AnimationLevel::runClipForHero(hero))
		return;
	ast->setClipIndex(AnimationLevel::runClipForHero(hero));
	ast->setCrossfadeDuration(0.12f);
}

static f32 heroPlanarSpeedSq(gg::Querier* q, gg::EntityID hero) {
	if (!q || !hero || !q->isHasComponent<Speed>(hero))
		return 0.0f;
	auto* sp = q->getComponent<Speed>(hero);
	f32 hx = 0.0f;
	f32 hz = 1.0f;
	sp->getHeadingXz(hx, hz);
	const f32 lin = sp->getLinear();
	const f32 vx = hx * lin + sp->getKnockVx();
	const f32 vz = hz * lin + sp->getKnockVz();
	return vx * vx + vz * vz;
}

/// 跑/走 ↔ 待机：无前进驱动且平面速度很低时切待机；有待机或冲刺驱动或速度明显时切跑（不改动推、撞返等片段）
/// idleAnimTimePhase：切入待机时写入 mTime，与另一人错开待机循环相位
static void syncHeroRunIdleFromDriveAndSpeed(gg::Querier* q, gg::EntityID hero, f32 idleAnimTimePhase) {
	if (!q || !hero || !q->isHasComponent<RC::AnimationState>(hero) || !q->isHasComponent<Speed>(hero))
		return;
	auto* ast = q->getComponent<RC::AnimationState>(hero);
	auto* sp = q->getComponent<Speed>(hero);
	const u32 cur = ast->mClipIndex;
	const f32 sq = heroPlanarSpeedSq(q, hero);
	const f32 drive = sp->getDriveTarget();

	constexpr f32 kDriveEps = 1.0e-4f;
	constexpr f32 kStopSpeed = 0.06f;
	constexpr f32 kMoveSpeed = 0.11f;
	const f32 stopSq = kStopSpeed * kStopSpeed;
	const f32 moveSq = kMoveSpeed * kMoveSpeed;

	if (AnimationLevel::isRunOrWalkForHero(hero, cur)) {
		if (sq < stopSq && drive <= kDriveEps) {
			ast->setClipIndex(AnimationLevel::idleClipForHero(hero));
			ast->setCrossfadeDuration(0.15f);
			ast->setTime(idleAnimTimePhase);
		}
		return;
	}
	if (AnimationLevel::isIdleClipForHero(hero, cur)) {
		if (sq > moveSq || drive > kDriveEps) {
			ast->setClipIndex(AnimationLevel::runClipForHero(hero));
			ast->setCrossfadeDuration(0.12f);
		}
	}
}

static void driveHeroForwardWithBoost(gg::Querier* q, gg::EntityID hero, f32 boostFrac01) {
	auto* lvl = EntityControlLevel::getActive();
	if (!lvl || !hero || !q)
		return;
	if (!q->isHasComponent<Direction>(hero) || !q->isHasComponent<Speed>(hero) || !q->isHasComponent<PlanarKinetics>(hero))
		return;

	auto* dirC = q->getComponent<Direction>(hero);
	auto* speed = q->getComponent<Speed>(hero);

	u32 curAnim = AnimationLevel::idleClipForHero(hero);
	if (q->isHasComponent<RC::AnimationState>(hero) && q->getComponent<RC::AnimationState>(hero))
		curAnim = q->getComponent<RC::AnimationState>(hero)->mClipIndex;

	const bool allowLoco = AnimationLevel::isLocomotionClipForHero(hero, curAnim);

	if (!allowLoco) {
		speed->setDriveTarget(0.0f);
		return;
	}

	constexpr f32 fwdX = 0.0f;
	constexpr f32 fwdZ = 1.0f;
	dirC->setDirXZ(fwdX, fwdZ);
	speed->setHeadingXz(fwdX, fwdZ);
	const f32 walkMult = (lvl->mWalkNoBoostSpeedMult > 1.0e-5f) ? lvl->mWalkNoBoostSpeedMult : 1.0f;
	f32 drive = lvl->mRunSpeed * walkMult + boostExtraFromFrac(boostFrac01);
	const f32 cap = lvl->mRunSpeed * ((lvl->mBoostMaxSpeedMult > 1.0f) ? lvl->mBoostMaxSpeedMult : 1.0f);
	if (drive > cap)
		drive = cap;
	speed->setDriveTarget(drive);

	applyRunClipIfNeeded(q, hero);
}

static void syncLocomotionAnimSpeedToLinear(gg::Querier* q, gg::EntityID hero) {
	auto* lvl = EntityControlLevel::getActive();
	if (!lvl || !hero || !q)
		return;
	if (!q->isHasComponent<Speed>(hero) || !q->isHasComponent<RC::AnimationState>(hero))
		return;

	auto* ast = q->getComponent<RC::AnimationState>(hero);
	const u32 cur = ast->mClipIndex;
	const bool loco = AnimationLevel::isLocomotionClipForHero(hero, cur);

	auto sm = RC::RenderCore::getInstance()->getSceneManager();
	if (!sm)
		return;

	if (!loco) {
		sm->setActiveAnimationPlaybackSpeed(hero, 1.0f);
		return;
	}

	if (AnimationLevel::isIdleClipForHero(hero, cur)) {
		sm->setActiveAnimationPlaybackSpeed(hero, 1.0f);
		return;
	}

	const f32 wm = (lvl->mWalkNoBoostSpeedMult > 1.0e-5f) ? lvl->mWalkNoBoostSpeedMult : 1.0f;
	const f32 ref = (lvl->mRunSpeed > 1.0e-4f) ? (lvl->mRunSpeed * wm) : 1.0f;
	const f32 lin = q->getComponent<Speed>(hero)->getLinear();
	f32 scale = lin / ref;
	if (!std::isfinite(scale))
		scale = 1.0f;
	scale = std::clamp(scale, 0.2f, 4.0f);
	sm->setActiveAnimationPlaybackSpeed(hero, scale);
}

static bool isInsideTutorialChunkFour(const gm::vec3& p) {
	const auto& grid = TestMapLoadLevel::mModelFourHezi;
	if (grid.empty() || grid[0].empty())
		return false;
	const int rows = static_cast<int>(grid.size());
	const int cols = static_cast<int>(grid[0].size());
	const f32 cellX = TestMapLoadLevel::mChunkColliderCellX;
	const f32 cellZ = TestMapLoadLevel::mChunkColliderCellZ;
	if (rows <= 0 || cols <= 0 || cellX <= 0.0f || cellZ <= 0.0f)
		return false;
	const f32 halfX = static_cast<f32>(cols) * cellX * 0.5f;
	const f32 halfZ = static_cast<f32>(rows) * cellZ * 0.5f;
	return (p[0] >= -halfX && p[0] <= halfX && p[2] >= -halfZ && p[2] <= halfZ);
}

static void stopHeroForwardIfNeeded(gg::Querier* q, gg::EntityID hero) {
	if (!q || !hero || !q->isHasComponent<Speed>(hero))
		return;
	q->getComponent<Speed>(hero)->setDriveTarget(0.0f);
}

} // namespace

EntityControlLevel::~EntityControlLevel() {
	if (s_active == this)
		s_active = nullptr;
}

void EntityControlLevel::destroy(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)adm;
	for (int i = 0; i < kCoupleRopeBeadCount; ++i) {
		const gg::EntityID e = mCoupleRopeBeadIds[i];
		if (e)
			cmd.removeEntities(e);
		if (gg::EntityID* p = TwoLevel::entityPtr("coupleRopeBead" + std::to_string(i)))
			*p = 0;
		mCoupleRopeBeadIds[i] = 0;
	}
	mCoupleRopeBeadIdsReady = false;
}

void EntityControlLevel::cacheCoupleRopeBeadIdsIfNeeded() {
	if (mCoupleRopeBeadIdsReady)
		return;
	for (int i = 0; i < kCoupleRopeBeadCount; ++i)
		mCoupleRopeBeadIds[i] = TwoLevel::entity("coupleRopeBead" + std::to_string(i));
	mCoupleRopeBeadIdsReady = true;
}

void EntityControlLevel::syncCoupleRopeBeadVisuals(gg::Querier* q, gg::EntityID heroA, gg::EntityID heroB) {
	if (!q || !heroA || !heroB)
		return;
	if (!q->isHasComponent<Position>(heroA) || !q->isHasComponent<Position>(heroB))
		return;

	cacheCoupleRopeBeadIdsIfNeeded();

	const gm::vec3 p1 = q->getComponent<Position>(heroA)->getPosition();
	const gm::vec3 p2 = q->getComponent<Position>(heroB)->getPosition();
	const f32 ox = p2[0] - p1[0];
	const f32 oz = p2[2] - p1[2];
	const f32 planarLen = std::sqrt(ox * ox + oz * oz);

	const f32 rest = (mCoupleRopeRestLength > 1.0e-5f) ? mCoupleRopeRestLength : 1.0e-5f;
	f32 slack01 = 0.0f;
	if (planarLen < rest)
		slack01 = 1.0f - planarLen / rest;
	slack01 = std::clamp(slack01, 0.0f, 1.0f);

	const f32 ay = mRopeVisualAttachY - 0.4f;
	const f32 ax = p1[0];
	const f32 ay0 = p1[1] + ay;
	const f32 az = p1[2] - 0.03;
	const f32 bx = p2[0];
	const f32 by0 = p2[1] + ay;
	const f32 bz = p2[2] - 0.03;

	constexpr f32 kPi = 3.14159265f;
	const f32 inv = (kCoupleRopeBeadCount > 1) ? (1.0f / static_cast<f32>(kCoupleRopeBeadCount - 1)) : 0.0f;
	const f32 sag = mRopeVisualMaxSag * slack01;

	for (int i = 0; i < kCoupleRopeBeadCount; ++i) {
		const gg::EntityID e = mCoupleRopeBeadIds[i];
		if (!e || !q->isHasComponent<Position>(e))
			continue;
		const f32 t = static_cast<f32>(i) * inv;
		const f32 lx = ax + (bx - ax) * t;
		const f32 ly = ay0 + (by0 - ay0) * t;
		const f32 lz = az + (bz - az) * t;
		const f32 droop = sag * std::sin(kPi * t);
		q->getComponent<Position>(e)->setPosition(lx, ly - droop - mCoupleRopeBeadWorldYDown, lz);
	}
}

void EntityControlLevel::applyCoupleRopePullXz(gg::Querier* q, gg::EntityID heroA, gg::EntityID heroB, f32 dt) {
	if (!q || !heroA || !heroB || heroA == heroB || dt <= 0.0f)
		return;
	if (!q->isHasComponent<Position>(heroA) || !q->isHasComponent<Position>(heroB))
		return;
	if (!q->isHasComponent<Speed>(heroA) || !q->isHasComponent<Speed>(heroB))
		return;

	const gm::vec3 p1 = q->getComponent<Position>(heroA)->getPosition();
	const gm::vec3 p2 = q->getComponent<Position>(heroB)->getPosition();
	const f32 ox = p2[0] - p1[0];
	const f32 oz = p2[2] - p1[2];
	const f32 len = std::sqrt(ox * ox + oz * oz);
	const f32 rest = (mCoupleRopeRestLength > 1.0e-5f) ? mCoupleRopeRestLength : 1.0e-5f;

	if (len < rest)
		mCoupleTension01 *= std::exp(-mCoupleSlackTensionDecayPerSec * dt);
	else
		mCoupleTension01 = std::min(1.0f, mCoupleTension01 + mCoupleTensionRecoverPerSec * dt);
	mCoupleTension01 = std::clamp(mCoupleTension01, 0.0f, 1.0f);

	const f32 T = mCoupleTension01;
	const f32 k = mCouplePullPerSecPerUnit;
	if (k <= 0.0f)
		return;

	const f32 targetPullPerSec = (T > 1.0e-5f && len > 1.0e-5f) ? (k * T * len) : 0.0f;
	const f32 tau = (mCouplePullInertiaTauSec > 1.0e-5f) ? mCouplePullInertiaTauSec : 1.0e-5f;
	const f32 alpha = 1.0f - std::exp(-dt / tau);
	mCoupleSmoothedPullPerSec += (targetPullPerSec - mCoupleSmoothedPullPerSec) * alpha;

	f32 pull = mCoupleSmoothedPullPerSec * dt;
	if (mCouplePullMaxDvPerFrame > 0.0f)
		pull = std::min(pull, mCouplePullMaxDvPerFrame);
	if (pull <= 1.0e-7f || !std::isfinite(pull))
		return;

	f32 ux = 0.0f;
	f32 uz = 0.0f;
	if (len > 1.0e-5f) {
		const f32 inv = 1.0f / len;
		ux = ox * inv;
		uz = oz * inv;
	}

	q->getComponent<Speed>(heroA)->addKnockVelocity(ux * pull, uz * pull);
	q->getComponent<Speed>(heroB)->addKnockVelocity(-ux * pull, -uz * pull);
}

void EntityControlLevel::runFrame(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)cmd;
	auto* q = adm.querier;
	if (!q)
		return;

	const f64 dtRaw = getLastFrameTime();
	const f32 dt = static_cast<f32>((dtRaw > 0.0 && dtRaw < 0.25) ? dtRaw : 0.0);
	const f32 rampT = (mBoostRampSec > 1.0e-5f) ? mBoostRampSec : 1.0e-5f;
	const f32 decayT = (mBoostDecaySec > 1.0e-5f) ? mBoostDecaySec : 1.0e-5f;
	const f32 rampUpPerSec = 1.0f / rampT;
	const f32 rampDownPerSec = 1.0f / decayT;

	const bool keySpace = mKeyboardState.test(static_cast<size_t>(gi::GameKey::Space));
	const bool keyEnter = mKeyboardState.test(static_cast<size_t>(gi::GameKey::Enter));

	if (keySpace) {
		mBoostFracP1 += dt * rampUpPerSec;
		if (mBoostFracP1 > 1.0f)
			mBoostFracP1 = 1.0f;
	} else {
		mBoostFracP1 -= dt * rampDownPerSec;
		if (mBoostFracP1 < 0.0f)
			mBoostFracP1 = 0.0f;
	}

	if (keyEnter) {
		mBoostFracP2 += dt * rampUpPerSec;
		if (mBoostFracP2 > 1.0f)
			mBoostFracP2 = 1.0f;
	} else {
		mBoostFracP2 -= dt * rampDownPerSec;
		if (mBoostFracP2 < 0.0f)
			mBoostFracP2 = 0.0f;
	}

	if (keySpace)
		mSpaceLateralHeldSec += dt;
	else
		mSpaceLateralHeldSec = 0.0f;

	if (keyEnter)
		mEnterLateralHeldSec += dt;
	else
		mEnterLateralHeldSec = 0.0f;

	gg::EntityID* pP1 = TwoLevel::entityPtr("heroOne");
	gg::EntityID* pP2 = TwoLevel::entityPtr("heroTwo");
	const gg::EntityID heroP1 = (pP1 && *pP1) ? *pP1 : gg::EntityID{};
	const gg::EntityID heroP2 = (pP2 && *pP2) ? *pP2 : gg::EntityID{};

	const bool tutorialMode = TestMapLoadLevel::isTutorialPhaseActive();
	if (tutorialMode && !mTutorialStarted && heroP1 && q->isHasComponent<Position>(heroP1)) 
	{
		
		const gm::vec3 p = q->getComponent<Position>(heroP1)->getPosition();

		if (!isInsideTutorialChunkFour(p))
			mTutorialStarted = true;

	}
	const bool fullRunLogic = (!tutorialMode || mTutorialStarted);
	const f32 baseRopeRestLen = mCoupleRopeRestLength;
	if (tutorialMode)
		mCoupleRopeRestLength = baseRopeRestLen * 2.0f;

	if (heroP1) {
		if (fullRunLogic || keySpace)
			driveHeroForwardWithBoost(q, heroP1, mBoostFracP1);
		else
			stopHeroForwardIfNeeded(q, heroP1);
	}
	if (heroP2) {
		if (fullRunLogic || keyEnter)
			driveHeroForwardWithBoost(q, heroP2, mBoostFracP2);
		else
			stopHeroForwardIfNeeded(q, heroP2);
	}

	const f32 latKnockScale = (mBoostLateralKnockScale > 0.0f) ? mBoostLateralKnockScale : 1.0f;

	if (fullRunLogic && keySpace && heroP1 && q->isHasComponent<Speed>(heroP1)) {
		const f32 latRamp = (mSpaceLateralRampSec > 1.0e-5f) ? mSpaceLateralRampSec : 1.0e-5f;
		const f32 wLat = std::clamp(mSpaceLateralHeldSec / latRamp, 0.0f, 1.0f);
		const f32 peak = mSpaceLateralPeakKnockPerSec * latKnockScale;
		if (std::isfinite(peak) && std::fabs(peak) > 1.0e-6f && wLat > 0.0f && dt > 0.0f) {
			const f32 dv = peak * wLat * dt;
			if (std::isfinite(dv) && std::fabs(dv) > 1.0e-7f)
				q->getComponent<Speed>(heroP1)->addKnockVelocity(dv, 0.0f);
		}
	}

	if (fullRunLogic && keyEnter && heroP2 && q->isHasComponent<Speed>(heroP2)) {
		const f32 latRamp = (mEnterLateralRampSec > 1.0e-5f) ? mEnterLateralRampSec : 1.0e-5f;
		const f32 wLat = std::clamp(mEnterLateralHeldSec / latRamp, 0.0f, 1.0f);
		const f32 peak = mEnterLateralPeakKnockPerSec * latKnockScale;
		if (std::isfinite(peak) && std::fabs(peak) > 1.0e-6f && wLat > 0.0f && dt > 0.0f) {
			const f32 dv = peak * wLat * dt;
			if (std::isfinite(dv) && std::fabs(dv) > 1.0e-7f)
				q->getComponent<Speed>(heroP2)->addKnockVelocity(dv, 0.0f);
		}
	}

	if (heroP1 && heroP2)
		applyCoupleRopePullXz(q, heroP1, heroP2, dt);
	else {
		mCoupleTension01 = 1.0f;
		mCoupleSmoothedPullPerSec = 0.0f;
	}

	PhysicsLevel::stepPlanarMotionForWorld(adm);
	PhysicsLevel::finishCollisionResponseForWorld(adm);
	PhysicsLevel::syncPlanarKineticsForWorld(adm);

	if (heroP1 && heroP2)
		syncCoupleRopeBeadVisuals(q, heroP1, heroP2);

	if (heroP1)
		syncHeroRunIdleFromDriveAndSpeed(q, heroP1, AnimationLevel::mIdleAnimTimePhaseHeroOne);
	if (heroP2)
		syncHeroRunIdleFromDriveAndSpeed(q, heroP2, AnimationLevel::mIdleAnimTimePhaseHeroTwo);

	if (heroP2)
		syncLocomotionAnimSpeedToLinear(q, heroP2);
	if (heroP1)
		syncLocomotionAnimSpeedToLinear(q, heroP1);

	// 教学阶段临时放大的绳松弛长度只在本帧生效，不污染常规关卡默认值。
	mCoupleRopeRestLength = baseRopeRestLen;
}

void EntityControlLevel::update(gg::Commands& cmd, gg::WorldAdmin& adm) {
	if (TestMapLoadLevel::isGameVictory())
		return;
	s_active = this;
	if (adm.querier)
		runFrame(cmd, adm);
	s_active = nullptr;
}

void EntityControlMust() {}

void ff_pin_entity_control_level_tu() {
	volatile unsigned n = 0u;
	n ^= 0xECu;
	(void)n;
}

REGISTER_LEVEL(EntityControlLevel);
