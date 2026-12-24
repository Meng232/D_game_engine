#pragma once

#include "../Component/Phycically/PhysicsAabb.hpp"
#include "../../src/globalAllocation/globalAllocation.h"

#include <unordered_map>

/**
 * PhysicsLevel — AABB 重叠检测；XZ 位移由 Speed 积分。
 * 仅 CollidableMovable 会受力；无该标记的体为静物，不受冲量/位移修正。
 * 与静物重叠：对本帧速度做「法向反弹」（只改可动物）；无 Speed 时仅用轻度挤出。
 */
class PhysicsLevel : public LevelBase {
public:
	inline static LevelSys::State LevelState = LevelSys::State::Null;

	inline static bool mHeroOneColliding = false;
	inline static bool mHeroTwoColliding = false;

	/// 朝 mDriveTarget 爬升 / 目标降低时回落；制动不低于加速，松加速后实际速度才跟得上目标
	inline static f32 mDriveAccel{ 42.0f };
	inline static f32 mDriveBrake{ 48.0f };
	inline static f32 mKnockImpulseSpeed{ 6.0f };
	inline static f32 mKnockDragPerSec{ 4.0f };
	inline static f32 mKnockStaticNudge{ 0.12f };
	/// 与静物法向碰撞的弹性系数（相对速度法向分量反弹：-(1+e)·v·n）
	inline static f32 mWallRestitution{ 0.2f };
	/// 仅 heroOne/heroTwo 撞静物时使用的 e（更弹）
	inline static f32 mHeroWallRestitution{ 0.58f };
	/// 撞墙（静物）时法向冲量 j = -(1+e)*vdot 再乘以此倍率
	inline static f32 mWallBounceImpulseScale{ 3.0f };
	/// 仅当 −vdot 大于此（真正朝墙压入）才叠墙弹，减轻贴墙每帧重复叠加导致的弹飞
	inline static f32 mWallBounceMinClosingSpeed{ 0.22f };
	/// 单帧墙法向冲量标量 j 上限（0 表示不限制）
	inline static f32 mWallBounceMaxJPerFrame{ 26.0f };
	/// 主角 knockVx/knockVz 合成速上限，多次碰撞后最后再夹一次（0 表示不限制）
	inline static f32 mHeroKnockPlanarSpeedCap{ 44.0f };

	/// 双可动 AABB 重叠时每帧互推：基础冲量 + 沿分离法向的相对接近速度 * 比例（更好「对撞」手感）
	inline static f32 mMutualKnockImpulseBase{ 10.0f };
	inline static f32 mMutualKnockRelativeScale{ 1.15f };
	inline static f32 mMutualKnockMaxImpulse{ 42.0f };
	/// 仅 heroOne↔heroTwo 互推时使用（比其他双可动更软，减轻两人贴靠时的弹开感）
	inline static f32 mHeroHeroMutualKnockImpulseBase{ 4.2f };
	inline static f32 mHeroHeroMutualKnockRelativeScale{ 0.5f };
	inline static f32 mHeroHeroMutualKnockMaxImpulse{ 16.0f };

	PhysicsLevel() = default;
	~PhysicsLevel() override = default;

	void init(gg::Commands& cmd, gg::WorldAdmin& adm) override;
	void update(gg::Commands& cmd, gg::WorldAdmin& adm) override;
	void destroy(gg::Commands& cmd, gg::WorldAdmin& adm) override;

	/// 先对所有带 Speed 的实体积分位移，再处理碰撞互推（由 EntityControl 帧末调用）
	static void stepPlanarMotionForWorld(gg::WorldAdmin& adm);
	static void finishCollisionResponseForWorld(gg::WorldAdmin& adm);
	/// 碰撞与击退结束后，把合成平面速度写入 PlanarKinetics（供下一帧动画等读取）
	static void syncPlanarKineticsForWorld(gg::WorldAdmin& adm);

private:
	void syncDebugAabbBoxes(gg::Commands& cmd, gg::WorldAdmin& adm);
	static void detectHeroVersusAllAabbCollision(gg::WorldAdmin& adm);
	static void integratePlanarFromSpeed(gg::WorldAdmin& adm, gg::EntityID e, f32 dt);
	/// sep 为 XZ 上 normalize(posA - posB)，A 沿 +sep、B 沿 -sep
	static void applyMutualSeparationKnockPair(gg::Querier* q, gg::EntityID a, gg::EntityID b, f32 sepX, f32 sepZ, f32 impulseMag);

	std::unordered_map<gg::EntityID, gg::EntityID> mDebugBoxByTarget;
};

void ff_pin_physics_level_tu();
