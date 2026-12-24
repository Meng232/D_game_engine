#pragma once

#include "../../src/globalAllocation/globalAllocation.h"
#include "../../src/globalAllocation/levelBase/mixin/timerMixin.hpp"
#include "../../src/globalAllocation/levelBase/mixin/inputMixin.hpp"
#include "../../src/RenderCore/dataConvert.h"

/**
 * GameCameraLevel — lookAt 为两主角位置中点；机位在中点世界 -Z 侧后退、抬高，
 * 视线沿世界 +Z 指向中点（与角色默认朝 +Z 一致：从「身后」看向前面）。
 * 任一玩家按住加速键（Space / Enter）时沿 -Z 额外后退（mSmoothedBoostPull + mCameraBoostExtraBack）；
 * 机位 Y 再略抬高（mCameraBoostLift）；两人同时按住时 Pull 上限更高。
 */
class GameCameraLevel : public LevelBase, public TimerMixin, public BasicInputSystem {
public:
	inline static LevelSys::State LevelState = LevelSys::State::Null;

	/// 两人 XZ 间距为 0 时，沿 -Z 相对中点后退的距离；总会再加上 heroGapXZ * mHeroGapDistanceCoeff
	f32 mCameraDistanceBase{ 6.2f };
	/// 间距每大 1，沿 -Z 再多退这么多（双人更易同框）
	f32 mHeroGapDistanceCoeff{ 0.72f };
	/// 机位在中点之上的基础高度；总抬高 = mCameraHeightBase + heroGapXZ * mCameraHeightGapCoeff
	f32 mCameraHeightBase{ 2.65f };
	/// 两人越远相机略抬高
	f32 mCameraHeightGapCoeff{ 0.15f };
	/// 距离与高度的平滑时间尺度（秒），exp(-dt/τ)
	f32 mCameraBlendTimeCoeff{ 0.45f };

	/// 仅一人按住加速时，额外后退距离（沿 -Z，加在基础跟随距离上）
	f32 mCameraBoostPullMaxOne{ 2.4f };
	/// 两人同时按住加速时，额外后退距离上限
	f32 mCameraBoostPullMaxBoth{ 4.6f };
	/// 额外后退的响应速度（秒），越小变焦越快
	f32 mCameraBoostPullTau{ 0.09f };
	/// 按住加速时，在基础机位上再抬高这么多（世界 Y，与 mSmoothedBoostUnit 同步平滑）
	f32 mCameraBoostLift{ 1.0f };
	/// 按住加速时，在 mSmoothedBoostPull 之外再沿 −Z 多退这么多
	f32 mCameraBoostExtraBack{ 1.0f };

	GameCameraLevel() = default;
	~GameCameraLevel() override = default;

	void init(gg::Commands& cmd, gg::WorldAdmin& adm) override;

	void update(gg::Commands& cmd, gg::WorldAdmin& adm) override;

	void destroy(gg::Commands& cmd, gg::WorldAdmin& adm) override {
		(void)cmd;
		(void)adm;
	}

private:
	f32 mSmoothedBaseDistance{ 6.2f };
	f32 mSmoothedBoostPull{ 0.0f };
	f32 mSmoothedHeightAbove{ 2.65f };
	/// 0～1：是否处于「加速机位」混合，与加速键同步平滑（用于抬高 + 额外后退各乘系数）
	f32 mSmoothedBoostUnit{ 0.0f };
};

REGISTER_LEVEL(GameCameraLevel);
