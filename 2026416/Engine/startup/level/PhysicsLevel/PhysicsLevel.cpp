#include "PhysicsLevel.h"

#include "../Component/Phycically/CollidableMovable.hpp"
#include "../Component/Phycically/HeroPushReactive.hpp"
#include "../Component/Phycically/PlanarKinetics.hpp"
#include "../Component/Phycically/Speed.hpp"
#include "gameCore.h"
#include "../../../gg/ecs/querier.hpp"
#include "../../src/component/basisComponent.h"
#include "../../src/component/sceneSystem.h"
#include "../../src/globalAllocation/levelBase/mixin/timerMixin.hpp"
#include "../TwoLevel/TwoLevel.hpp"
#include "physicsDebugBoxes.h"

#include <cmath>
#include <unordered_set>
#include <vector>

#include <level/TestMapLoadLevel/TestMapLoadLevel.hpp>

namespace {

// 进入关卡后的首帧常伴随加载尖峰：跳过若干帧平面积分，防止角色“开场位移”。
int gPhysicsSkipPlanarSteps = 0;
constexpr f32 kPhysicsDropFrameDt = 0.10f;
constexpr f32 kPhysicsMaxIntegrateDt = 0.05f;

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

inline void sync_debug_mesh(gg::Querier& q, gg::EntityID tgt, const gm::vec3& wmin, const gm::vec3& wmax) {
	if (!tgt) return;
	if (!q.isHasComponent<Position>(tgt) || !q.isHasComponent<Scale>(tgt))
		return;
	auto* ps = q.getComponent<Position>(tgt);
	auto* sc = q.getComponent<Scale>(tgt);
	const gm::vec3 c{
		(wmin[0] + wmax[0]) * 0.5f,
		(wmin[1] + wmax[1]) * 0.5f,
		(wmin[2] + wmax[2]) * 0.5f
	};
	ps->setPosition(c[0], c[1], c[2]);
	const gm::vec3 ext{
		wmax[0] - wmin[0],
		wmax[1] - wmin[1],
		wmax[2] - wmin[2]
	};
	sc->setScale<0>(ext[0]);
	sc->setScale<1>(ext[1]);
	sc->setScale<2>(ext[2]);
}

inline bool finiteXZ(f32 x, f32 z) {
	return std::isfinite(static_cast<double>(x)) && std::isfinite(static_cast<double>(z));
}

inline bool safeNormalizeXZ(f32& x, f32& z) {
	if (!finiteXZ(x, z)) {
		x = 0.0f;
		z = 0.0f;
		return false;
	}
	const f32 len2 = x * x + z * z;
	if (len2 < 1e-10f) {
		x = 0.0f;
		z = 0.0f;
		return false;
	}
	const f32 inv = 1.0f / std::sqrt(len2);
	x *= inv;
	z *= inv;
	return true;
}

static bool isSeparationParticipant(gg::Querier* q, gg::EntityID e) {
	if (!e || !q) return false;
	if (!q->isHasComponent<PhysicsAabb>(e) || !q->isHasComponent<Position>(e)) return false;
	return q->isHasComponent<CollidableMovable>(e);
}

static bool isHeroEntity(gg::EntityID e) {
	return e == TwoLevel::entity("heroOne") || e == TwoLevel::entity("heroTwo");
}

static bool isHeroPairLikeEntity(gg::Querier* q, gg::EntityID e) {
	if (!q || !e || !q->isHasComponent<HeroPushReactive>(e))
		return false;
	return q->getComponent<HeroPushReactive>(e)->collideAsHeroPairLike;
}

static bool isHeroOnlyReactiveEntity(gg::Querier* q, gg::EntityID e) {
	if (!q || !e || !q->isHasComponent<HeroPushReactive>(e))
		return false;
	return q->getComponent<HeroPushReactive>(e)->heroCollisionOnly;
}

static gg::EntityID findFirstOverlapOther(gg::Querier* q, gg::EntityID self) {
	if (!self || !q) return 0;
	if (!q->isHasComponent<PhysicsAabb>(self) || !q->isHasComponent<Position>(self))
		return 0;

	const auto candidates = q->Query<With<PhysicsAabb, Position>>();
	const gm::vec3 ph = q->getComponent<Position>(self)->getPosition();
	const PhysicsAabb* ah = q->getComponent<PhysicsAabb>(self);
	gm::vec3 hMin{}, hMax{};
	world_aabb_from_offsets(ph, *ah, hMin, hMax);

	for (gg::EntityID o : candidates) {
		if (o == self) continue;
		if (!q->isHasComponent<PhysicsAabb>(o) || !q->isHasComponent<Position>(o)) continue;
		const gm::vec3 po = q->getComponent<Position>(o)->getPosition();
		const PhysicsAabb* ao = q->getComponent<PhysicsAabb>(o);
		gm::vec3 oMin{}, oMax{};
		world_aabb_from_offsets(po, *ao, oMin, oMax);
		if (aabb_intersects_xyz(hMin, hMax, oMin, oMax))
			return o;
	}
	return 0;
}

static void getPlanarVelocityFromSpeed(gg::Querier* q, gg::EntityID e, f32& vx, f32& vz) {
	vx = 0.0f;
	vz = 0.0f;
	if (!e || !q || !q->isHasComponent<Speed>(e))
		return;
	auto* sp = q->getComponent<Speed>(e);
	f32 hx = 0.0f;
	f32 hz = 1.0f;
	sp->getHeadingXz(hx, hz);
	if (!safeNormalizeXZ(hx, hz)) {
		hx = 0.0f;
		hz = 1.0f;
	}
	vx = hx * sp->getLinear() + sp->getKnockVx();
	vz = hz * sp->getLinear() + sp->getKnockVz();
}

} // namespace

void PhysicsLevel::applyMutualSeparationKnockPair(gg::Querier* q, gg::EntityID a, gg::EntityID b, f32 dx, f32 dz, f32 impulseMag) {
	if (!q || !a || !b || a == b) return;
	if (!isSeparationParticipant(q, a) || !isSeparationParticipant(q, b))
		return;
	const f32 imp = (impulseMag > 0.0f) ? impulseMag : PhysicsLevel::mKnockImpulseSpeed;
	const f32 nud = PhysicsLevel::mKnockStaticNudge;

	if (q->isHasComponent<Speed>(a))
		q->getComponent<Speed>(a)->addKnockVelocity(dx * imp, dz * imp);
	else if (nud > 0.0f && q->isHasComponent<Position>(a)) {
		auto* posA = q->getComponent<Position>(a);
		posA->addPosition<0>(dx * nud);
		posA->addPosition<2>(dz * nud);
	}

	if (q->isHasComponent<Speed>(b))
		q->getComponent<Speed>(b)->addKnockVelocity(-dx * imp, -dz * imp);
	else if (nud > 0.0f && q->isHasComponent<Position>(b)) {
		auto* posB = q->getComponent<Position>(b);
		posB->addPosition<0>(-dx * nud);
		posB->addPosition<2>(-dz * nud);
	}
}

void PhysicsLevel::init(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)cmd;
	(void)adm;
	mDebugBoxByTarget.clear();
	mHeroOneColliding = false;
	mHeroTwoColliding = false;
	gPhysicsSkipPlanarSteps = 1;
}

void PhysicsLevel::detectHeroVersusAllAabbCollision(gg::WorldAdmin& adm) {
	mHeroOneColliding = false;
	mHeroTwoColliding = false;
	if (!adm.querier) return;

	auto* q = adm.querier;

	auto tryHero = [&](gg::EntityID hero, bool& outHit) {
		if (!hero) return;
		if (!q->isHasComponent<PhysicsAabb>(hero) || !q->isHasComponent<Position>(hero)) return;
		const gg::EntityID o = findFirstOverlapOther(q, hero);
		outHit = (o != 0);
	};

	tryHero(TwoLevel::entity("heroOne"), mHeroOneColliding);
	tryHero(TwoLevel::entity("heroTwo"), mHeroTwoColliding);
}

void PhysicsLevel::stepPlanarMotionForWorld(gg::WorldAdmin& adm) {
	if (gPhysicsSkipPlanarSteps > 0) {
		--gPhysicsSkipPlanarSteps;
		return;
	}
	const f32 rawDt = static_cast<f32>(TimerManager::getInstance()->getLastFrameTime());
	// 切场景/加载阶段可能出现秒级 dt 尖峰：大于阈值直接丢弃本帧积分。
	if (!std::isfinite(rawDt) || rawDt <= 0.0f)
		return;
	if (rawDt > kPhysicsDropFrameDt)
		return;
	f32 dt = rawDt;
	if (dt > kPhysicsMaxIntegrateDt)
		dt = kPhysicsMaxIntegrateDt;
	if (!adm.querier)
		return;
	for (gg::EntityID e : adm.querier->Query<With<Speed, Position>>())
		integratePlanarFromSpeed(adm, e, dt);
}

void PhysicsLevel::finishCollisionResponseForWorld(gg::WorldAdmin& adm) {
	if (!adm.querier) return;
	auto* q = adm.querier;
	const f32 frameDt = static_cast<f32>(TimerManager::getInstance()->getLastFrameTime());
	const f32 dt = (std::isfinite(static_cast<double>(frameDt)) && frameDt > 0.0f) ? frameDt : 0.0f;

	detectHeroVersusAllAabbCollision(adm);

	// 先处理“定时短位移”障碍的持续段：到时自动停。
	for (gg::EntityID e : q->Query<With<HeroPushReactive, Speed>>()) {
		if (!q->isHasComponent<HeroPushReactive>(e) || !q->isHasComponent<Speed>(e))
			continue;
		auto* hp = q->getComponent<HeroPushReactive>(e);
		auto* sp = q->getComponent<Speed>(e);
		if (!hp->timedMoveOnCollision)
			continue;
		if (hp->timedMoveRemainSec > 0.0f) {
			hp->timedMoveRemainSec = std::max(0.0f, hp->timedMoveRemainSec - dt);
			if (hp->timedMoveRemainSec <= 0.0f)
				sp->setDriveTarget(0.0f);
		}
	}

	std::vector<gg::EntityID> participants;
	for (gg::EntityID e : q->Query<With<PhysicsAabb, Position>>()) {
		if (isSeparationParticipant(q, e))
			participants.push_back(e);
	}

	for (gg::EntityID p : participants) {
		const gg::EntityID o = findFirstOverlapOther(q, p);
		const bool hitting = (o != 0);

		if (hitting && o && q->isHasComponent<Position>(p) && q->isHasComponent<Position>(o)) {
			const gm::vec3 pp = q->getComponent<Position>(p)->getPosition();
			const gm::vec3 po = q->getComponent<Position>(o)->getPosition();
			f32 nx = pp[0] - po[0];
			f32 nz = pp[2] - po[2];
			if (!safeNormalizeXZ(nx, nz)) {
				nx = 1.0f;
				nz = 0.0f;
			}

			const bool otherMovable = isSeparationParticipant(q, o);

			if (!otherMovable) {
				if (isHeroOnlyReactiveEntity(q, p) && !isHeroEntity(o))
					continue;
				auto triggerTimedMove = [&](gg::EntityID mover, f32 dirX, f32 dirZ) {
					if (!mover || !q->isHasComponent<HeroPushReactive>(mover) || !q->isHasComponent<Speed>(mover))
						return;
					auto* hpMover = q->getComponent<HeroPushReactive>(mover);
					if (!hpMover->timedMoveOnCollision)
						return;
					if (!safeNormalizeXZ(dirX, dirZ)) {
						dirX = 1.0f;
						dirZ = 0.0f;
					}
					auto* spMover = q->getComponent<Speed>(mover);
					spMover->setHeadingXz(dirX, dirZ);
					spMover->setDriveTarget(std::max(0.0f, hpMover->timedMoveSpeed));
					hpMover->timedMoveRemainSec = std::max(0.0f, hpMover->timedMoveDurationSec);
				};

				// 仅主角可推动的静物障碍：与 hero 重叠时，障碍沿远离主角方向微移。
				if (isHeroEntity(p) && q->isHasComponent<HeroPushReactive>(o) && q->isHasComponent<Position>(o)) {
					auto* hp = q->getComponent<HeroPushReactive>(o);
					const f32 nudge = hp->pushNudgePerFrame;
					if (std::isfinite(nudge) && nudge > 0.0f) {
						if (q->isHasComponent<Speed>(o)) {
							// 可动物体走 speed/knock 通道。可选“持续清障”模式：按左右粗分给恒定驱动速度。
							auto* sp = q->getComponent<Speed>(o);
							if (hp->sustainMoveAfterHit) {
								f32 dirX = -nx;
								f32 dirZ = -nz;
								if (hp->sideClassifyByXOnly) {
									const f32 px = pp[0];
									const f32 ox = po[0];
									dirX = (px <= ox) ? 1.0f : -1.0f;
									dirZ = 0.0f;
								}
								sp->setHeadingXz(dirX, dirZ);
								sp->setDriveTarget(std::max(0.0f, hp->sustainMoveSpeed));
								sp->addKnockVelocity(dirX * nudge * 2.0f, dirZ * nudge * 2.0f);
							} else if (hp->timedMoveOnCollision) {
								f32 dirX = -nx;
								f32 dirZ = -nz;
								if (hp->sideClassifyByXOnly) {
									const f32 px = pp[0];
									const f32 ox = po[0];
									dirX = (px <= ox) ? 1.0f : -1.0f;
									dirZ = 0.0f;
								}
								triggerTimedMove(o, dirX, dirZ);
								sp->addKnockVelocity(dirX * nudge, dirZ * nudge);
							} else {
								sp->addKnockVelocity(-nx * nudge, -nz * nudge);
							}
						} else {
							auto* poMove = q->getComponent<Position>(o);
							poMove->addPosition<0>(-nx * nudge);
							poMove->addPosition<2>(-nz * nudge);
						}
					}
				}
				// 静物：可动物法向反弹；主角用更高 mHeroWallRestitution
				if (q->isHasComponent<Speed>(p)) {
					f32 vx = 0.0f;
					f32 vz = 0.0f;
					getPlanarVelocityFromSpeed(q, p, vx, vz);
					const f32 vdot = vx * nx + vz * nz;
					const f32 minClose = PhysicsLevel::mWallBounceMinClosingSpeed;
					if (vdot < -minClose) {
						f32 e = PhysicsLevel::mWallRestitution;
						if (isHeroEntity(p))
							e = PhysicsLevel::mHeroWallRestitution;
						const f32 scale = PhysicsLevel::mWallBounceImpulseScale;
						f32 j = -(1.0f + e) * vdot * (std::isfinite(scale) ? scale : 1.0f);
						const f32 jcap = PhysicsLevel::mWallBounceMaxJPerFrame;
						if (jcap > 0.0f)
							j = std::min(j, jcap);
						if (std::isfinite(j) && j > 0.0f)
							q->getComponent<Speed>(p)->addKnockVelocity(j * nx, j * nz);
					}
					// 可动物障碍（如木桶）撞墙后触发“定时短位移”。
					triggerTimedMove(p, nx, nz);
				} else if (PhysicsLevel::mKnockStaticNudge > 0.0f) {
					auto* pos = q->getComponent<Position>(p);
					pos->addPosition<0>(nx * PhysicsLevel::mKnockStaticNudge);
					pos->addPosition<2>(nz * PhysicsLevel::mKnockStaticNudge);
				}
			} else {
				if ((isHeroOnlyReactiveEntity(q, p) && !isHeroEntity(o))
					|| (isHeroOnlyReactiveEntity(q, o) && !isHeroEntity(p))) {
					continue;
				}
				auto triggerReactiveFromHeroHit = [&](gg::EntityID reactiveE, const gm::vec3& heroPos, const gm::vec3& reactivePos) {
					if (!reactiveE || !q->isHasComponent<HeroPushReactive>(reactiveE) || !q->isHasComponent<Speed>(reactiveE))
						return;
					auto* hp = q->getComponent<HeroPushReactive>(reactiveE);
					auto* sp = q->getComponent<Speed>(reactiveE);
					f32 dirX = reactivePos[0] - heroPos[0];
					f32 dirZ = reactivePos[2] - heroPos[2];
					if (hp->sideClassifyByXOnly) {
						// hero 在左(含左前/左后)就统一往 +X，右侧统一往 -X
						dirX = (heroPos[0] <= reactivePos[0]) ? 1.0f : -1.0f;
						dirZ = 0.0f;
					}
					if (!safeNormalizeXZ(dirX, dirZ)) {
						dirX = 1.0f;
						dirZ = 0.0f;
					}
					if (hp->sustainMoveAfterHit) {
						sp->setHeadingXz(dirX, dirZ);
						sp->setDriveTarget(std::max(0.0f, hp->sustainMoveSpeed));
						sp->addKnockVelocity(dirX * hp->pushNudgePerFrame * 2.0f, dirZ * hp->pushNudgePerFrame * 2.0f);
					} else if (hp->timedMoveOnCollision) {
						sp->setHeadingXz(dirX, dirZ);
						sp->setDriveTarget(std::max(0.0f, hp->timedMoveSpeed));
						hp->timedMoveRemainSec = std::max(0.0f, hp->timedMoveDurationSec);
						sp->addKnockVelocity(dirX * hp->pushNudgePerFrame, dirZ * hp->pushNudgePerFrame);
					}
				};
				if (isHeroEntity(p) && q->isHasComponent<HeroPushReactive>(o))
					triggerReactiveFromHeroHit(o, pp, po);
				if (isHeroEntity(o) && q->isHasComponent<HeroPushReactive>(p))
					triggerReactiveFromHeroHit(p, po, pp);

				// 双可动：重叠期间每帧互推；冲量随「沿分离法向的相对接近速度」增大（走动对撞更明显）
				if (p < o && q->isHasComponent<Speed>(p) && q->isHasComponent<Speed>(o)) {
					f32 vpx = 0.0f;
					f32 vpz = 0.0f;
					f32 vox = 0.0f;
					f32 voz = 0.0f;
					getPlanarVelocityFromSpeed(q, p, vpx, vpz);
					getPlanarVelocityFromSpeed(q, o, vox, voz);
					const f32 u = (vpx - vox) * nx + (vpz - voz) * nz;
					const bool heroPair = (isHeroEntity(p) || isHeroPairLikeEntity(q, p))
						&& (isHeroEntity(o) || isHeroPairLikeEntity(q, o));
					f32 impBase = PhysicsLevel::mMutualKnockImpulseBase;
					f32 relScale = PhysicsLevel::mMutualKnockRelativeScale;
					f32 impCap = PhysicsLevel::mMutualKnockMaxImpulse;
					if (heroPair) {
						impBase = PhysicsLevel::mHeroHeroMutualKnockImpulseBase;
						relScale = PhysicsLevel::mHeroHeroMutualKnockRelativeScale;
						impCap = PhysicsLevel::mHeroHeroMutualKnockMaxImpulse;
					}
					f32 imp = impBase;
					if (u > 0.0f)
						imp += u * relScale;
					if (impCap > 0.0f)
						imp = std::min(imp, impCap);
					PhysicsLevel::applyMutualSeparationKnockPair(q, p, o, nx, nz, imp);
				}
			}
		}
	}

	const f32 heroKnockCap = PhysicsLevel::mHeroKnockPlanarSpeedCap;
	if (heroKnockCap > 0.0f) {
		auto clampOne = [&](gg::EntityID h) {
			if (!h || !q->isHasComponent<Speed>(h))
				return;
			q->getComponent<Speed>(h)->clampKnockPlanarMagnitude(heroKnockCap);
		};
		clampOne(TwoLevel::entity("heroOne"));
		clampOne(TwoLevel::entity("heroTwo"));
	}
}

void PhysicsLevel::syncPlanarKineticsForWorld(gg::WorldAdmin& adm) {
	if (!adm.querier) return;
	auto* q = adm.querier;
	for (gg::EntityID e : q->Query<With<Speed, PlanarKinetics>>()) {
		f32 vx = 0.0f;
		f32 vz = 0.0f;
		getPlanarVelocityFromSpeed(q, e, vx, vz);
		q->getComponent<PlanarKinetics>(e)->setFromPlanarVelocity(vx, vz);
	}
}

void PhysicsLevel::integratePlanarFromSpeed(gg::WorldAdmin& adm, gg::EntityID e, f32 dt) {
	if (!e || !adm.querier) return;
	auto* q = adm.querier;
	if (!q->isHasComponent<Position>(e) || !q->isHasComponent<Speed>(e)) return;

	auto* sp = q->getComponent<Speed>(e);
	sp->integrateScalars(dt, PhysicsLevel::mDriveAccel, PhysicsLevel::mDriveBrake, PhysicsLevel::mKnockDragPerSec);

	f32 hx = 0.0f;
	f32 hz = 0.0f;
	sp->getHeadingXz(hx, hz);
	if (!safeNormalizeXZ(hx, hz)) {
		hx = 0.0f;
		hz = 1.0f;
	}

	const f32 lin = sp->getLinear();
	const f32 kvx = sp->getKnockVx();
	const f32 kvz = sp->getKnockVz();

	const f32 vx = hx * lin + kvx;
	const f32 vz = hz * lin + kvz;
	if (!finiteXZ(vx, vz))
		return;

	auto* pos = q->getComponent<Position>(e);
	pos->addPosition<0>(vx * dt);
	pos->addPosition<2>(vz * dt);
}

void PhysicsLevel::syncDebugAabbBoxes(gg::Commands& cmd, gg::WorldAdmin& adm) {
	if (!adm.querier) return;

	auto ents = adm.querier->Query<With<PhysicsAabb, Position>>();
	std::unordered_set<gg::EntityID> seen;
	seen.reserve(ents.size());

	gm::vec3 wmin{};
	gm::vec3 wmax{};

	for (gg::EntityID e : ents) {
		if (!adm.querier->isHasComponent<PhysicsAabb>(e) || !adm.querier->isHasComponent<Position>(e))
			continue;
		auto* box = adm.querier->getComponent<PhysicsAabb>(e);
		auto* pos = adm.querier->getComponent<Position>(e);

		const gm::vec3 p = pos->getPosition();
		world_aabb_from_offsets(p, *box, wmin, wmax);
		seen.insert(e);

		auto jt = mDebugBoxByTarget.find(e);
		if (jt == mDebugBoxByTarget.end()) {
			const gg::EntityID dbg = physics_debug_spawn_aabb_box(cmd, wmin, wmax);
			if (dbg)
				mDebugBoxByTarget.emplace(e, dbg);
			continue;
		}
		sync_debug_mesh(*adm.querier, jt->second, wmin, wmax);
	}

	for (auto it = mDebugBoxByTarget.begin(); it != mDebugBoxByTarget.end();) {
		if (!seen.count(it->first)) {
			if (it->second)
				cmd.removeEntities(it->second);
			it = mDebugBoxByTarget.erase(it);
		} else
			++it;
	}
}

void PhysicsLevel::update(gg::Commands& cmd, gg::WorldAdmin& adm) {
	if (TestMapLoadLevel::isGameVictory()) {
		(void)cmd;
		(void)adm;
		return;
	}
#if FF_DEBUG_PHYSICS_AABB
	syncDebugAabbBoxes(cmd, adm);
#else
	(void)cmd;
	(void)adm;
#endif
}

void PhysicsLevel::destroy(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)adm;
#if FF_DEBUG_PHYSICS_AABB
	for (const auto& kv : mDebugBoxByTarget) {
		if (kv.second)
			cmd.removeEntities(kv.second);
	}
#endif
	mDebugBoxByTarget.clear();
	mHeroOneColliding = false;
	mHeroTwoColliding = false;
}

REGISTER_LEVEL(PhysicsLevel);

void ff_pin_physics_level_tu() {}
