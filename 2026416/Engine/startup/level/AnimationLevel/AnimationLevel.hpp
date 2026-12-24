#pragma once

#include "../../src/globalAllocation/globalAllocation.h"
#include "../../src/component/sceneSystem.h"
#include "../TwoLevel/TwoLevel.hpp"

/// J 键切换骨骼片段（双主角同步）。移动时 EntityControl 固定跑片（+Z 受力）。
class AnimationLevel : public LevelBase, public BasicInputSystem {
public:
	static constexpr u32 mClipCount = 5;

	/// 1P ruralPerson.glb 动画顺序：待机 | 推 | 跑 | 后退(撞) | 走；2P personTwoP2.glb 见 mP2Stop/mP2Run/mP2Walk
	static constexpr u32 mClipIdle = 0;
	static constexpr u32 mClipPush = 1;
	static constexpr u32 mClipRun = 2;
	static constexpr u32 mClipKnockBack = 3;
	static constexpr u32 mClipWalk = 4;


	// p2（personTwoP2.glb）动画片段索引
	static constexpr u32 mP2Run = 1; // 跑步
	static constexpr u32 mP2Walk = 2; // 走步
	static constexpr u32 mP2Stop = 0; // 待机
	/// J 键取模上限的兜底；运行时优先用 SceneManager 里 personTwoP2 的实际片段数，避免段数多于 3 时「切到 3 就回不去」
	static constexpr u32 mHeroTwoClipCount = 3u;

	/// heroTwo 使用 personTwoP2 的三段动画；其余逻辑仍用 mClip*（ruralPerson）
	static bool heroUsesP2Anims(gg::EntityID e) {
		return e && e == TwoLevel::entity("heroTwo");
	}
	static bool isP2LocomotionClip(u32 clipIdx) {
		return clipIdx == mP2Stop || clipIdx == mP2Run || clipIdx == mP2Walk;
	}
	static bool isP1LocomotionClip(u32 clipIdx) {
		return clipIdx == mClipIdle || clipIdx == mClipPush || clipIdx == mClipWalk
			|| clipIdx == mClipRun || clipIdx == mClipKnockBack;
	}
	static bool isLocomotionClipForHero(gg::EntityID e, u32 clipIdx) {
		return heroUsesP2Anims(e) ? isP2LocomotionClip(clipIdx) : isP1LocomotionClip(clipIdx);
	}
	static bool isIdleClipForHero(gg::EntityID e, u32 clipIdx) {
		return heroUsesP2Anims(e) ? (clipIdx == mP2Stop) : (clipIdx == mClipIdle);
	}
	static bool isRunClipForHero(gg::EntityID e, u32 clipIdx) {
		return heroUsesP2Anims(e) ? (clipIdx == mP2Run) : (clipIdx == mClipRun);
	}
	static bool isWalkClipForHero(gg::EntityID e, u32 clipIdx) {
		return heroUsesP2Anims(e) ? (clipIdx == mP2Walk) : (clipIdx == mClipWalk);
	}
	static bool isRunOrWalkForHero(gg::EntityID e, u32 clipIdx) {
		return isRunClipForHero(e, clipIdx) || isWalkClipForHero(e, clipIdx);
	}
	static u32 idleClipForHero(gg::EntityID e) {
		return heroUsesP2Anims(e) ? mP2Stop : mClipIdle;
	}
	static u32 runClipForHero(gg::EntityID e) {
		return heroUsesP2Anims(e) ? mP2Run : mClipRun;
	}

	/// 待机片段在 AnimationState::mTime 上的基准相位（秒）：1P/2P 不同，且从跑切回待机时会再次写入，避免长时间同跑后仍同拍
	static constexpr f32 mIdleAnimTimePhaseHeroOne = 0.0f;
	static constexpr f32 mIdleAnimTimePhaseHeroTwo = 4.37f;

	inline static LevelSys::State LevelState = LevelSys::State::Null;

	AnimationLevel() = default;
	~AnimationLevel() override = default;

	void init(gg::Commands& cmd, gg::WorldAdmin& adm) override {
		(void)cmd;
		(void)adm;
		mPrevJ = false;
	}

	void update(gg::Commands& cmd, gg::WorldAdmin& adm) override;

	void destroy(gg::Commands& cmd, gg::WorldAdmin& adm) override {
		(void)cmd;
		(void)adm;
	}

private:
	bool mPrevJ{ false };
};

/** gameTest 等入口应调用一次，防止链接器丢弃本 TU 致使 REGISTER_LEVEL(AnimationLevel) 从未运行 */
void ff_pin_animation_level_tu();
