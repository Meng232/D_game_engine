#pragma once

#include "../../../src/component/basisComponent.h"

/**
 * 仅响应主角(heroOne/heroTwo)碰撞推动的静态障碍标记。
 * 需与 PhysicsAabb + Position 同用；不参与双可动物互推。
 */
struct HeroPushReactive : public WorldChange<HeroPushReactive> {
	/// 与主角重叠时，每帧沿远离主角方向的平面位移（世界单位）
	f32 pushNudgePerFrame{ 0.14f };
	/// 碰撞一次后持续移动，直到区块重置（movePhysBundleToAnchor）清零
	bool sustainMoveAfterHit{ false };
	/// sustainMoveAfterHit=true 时的持续速度（世界单位/秒）
	f32 sustainMoveSpeed{ 8.0f };
	/// 为 true 时按左右粗分：主角在左(含左前/左后)则障碍向 +X，反之向 -X
	bool sideClassifyByXOnly{ true };
	/// 为 true 时，在双可动碰撞里按“人物对人物”参数处理（不是建筑/墙体手感）
	bool collideAsHeroPairLike{ false };
	/// 为 true 时只响应 hero 碰撞（忽略墙与其他非 hero 可动物）
	bool heroCollisionOnly{ false };
	/// 为 true 时，碰到人或墙后按固定时长/速度移动一小段，然后自动停下
	bool timedMoveOnCollision{ false };
	/// timedMoveOnCollision=true 时的持续时长（秒）
	f32 timedMoveDurationSec{ 0.35f };
	/// timedMoveOnCollision=true 时的速度（世界单位/秒）
	f32 timedMoveSpeed{ 4.0f };
	/// 运行时剩余时间（秒）
	f32 timedMoveRemainSec{ 0.0f };

	HeroPushReactive() = default;
	explicit HeroPushReactive(f32 nudge) : pushNudgePerFrame(nudge) {}
	HeroPushReactive(
		f32 nudge,
		bool sustain,
		f32 sustainSpeed,
		bool xOnly,
		bool asHeroPair,
		bool heroOnly,
		bool timedMove,
		f32 timedDurationSec,
		f32 timedSpeed)
		: pushNudgePerFrame(nudge),
		sustainMoveAfterHit(sustain),
		sustainMoveSpeed(sustainSpeed),
		sideClassifyByXOnly(xOnly),
		collideAsHeroPairLike(asHeroPair),
		heroCollisionOnly(heroOnly),
		timedMoveOnCollision(timedMove),
		timedMoveDurationSec(timedDurationSec),
		timedMoveSpeed(timedSpeed) {
	}
};
