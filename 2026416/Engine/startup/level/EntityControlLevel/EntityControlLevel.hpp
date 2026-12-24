#pragma once

#include "../../src/globalAllocation/globalAllocation.h"
#include "../../src/globalAllocation/levelBase/mixin/inputMixin.hpp"
#include "../../src/globalAllocation/levelBase/mixin/timerMixin.hpp"
#include "../../src/component/basisComponent.h"
#include "../../src/component/sceneSystem.h"
#include "../../src/RenderCore/renderCore.h"
#include "../../src/RenderCore/core.h"
#include "../../src/RenderCore/dataConvert.h"
#include "gameCore.h"
#include "../TwoLevel/TwoLevel.hpp"
#include "../PhysicsLevel/physicsDebugBoxes.h"
#include "../AnimationLevel/AnimationLevel.hpp"

/** heroOne=1P，heroTwo=2P。+Z 前进。空格/回车：冲刺 + 横向 knock。
 *  双人绳在水平面 XZ 上：松弛长度用平面距离 √(ΔX²+ΔZ²)，拉力沿两人连线（含前后 Z）；世界竖直为 Y，平面运动仍只积 XZ。 */
class EntityControlLevel : public LevelBase, public BasicInputSystem, public TimerMixin {
public:
	static EntityControlLevel* getActive() noexcept { return s_active; }

	f32 mRunSpeed{ 7.7f };
	f32 mBoostMaxSpeedMult{ 2.5f };
	f32 mBoostRampSec{ 0.16f };
	f32 mBoostDecaySec{ 0.07f };
	/// 不按加速时的前进目标 = mRunSpeed × 本值；冲刺叠加上限仍用 mRunSpeed×mBoostMaxSpeedMult（加速段不按本系数放大）
	f32 mWalkNoBoostSpeedMult{ 1.8f };
	/// Space/Enter 横向 knock 在 mSpace/EnterLateralPeakKnockPerSec 上再乘本系数
	f32 mBoostLateralKnockScale{ 1.5f };

	/// 按住空格时横向力从 0 线性爬到满经历的时间（秒）
	f32 mSpaceLateralRampSec{ 0.12f };
	/// 满爬坡时每秒叠加的 knockVx（负为左 −X，正为右 +X）
	f32 mSpaceLateralPeakKnockPerSec{ -20.0f };

	/// 回车作用在 heroTwo：爬坡更短、峰值更大
	f32 mEnterLateralRampSec{ 0.12f };
	f32 mEnterLateralPeakKnockPerSec{ 20.0f };

	/// 水平面绳松弛长度：平面距 √(ΔX²+ΔZ²) 小于此视为绳松，张力缓慢衰减
	f32 mCoupleRopeRestLength{ 3.4f };
	/// 拉力率 ≈ 系数 × 张力 × 平面距；越大沿 XZ 连线相互拉拢越强
	f32 mCouplePullPerSecPerUnit{ 3.2f };
	f32 mCoupleSlackTensionDecayPerSec{ 1.5f };
	f32 mCoupleTensionRecoverPerSec{ 4.0f };
	/// 每帧每角色绳冲量标量 dv 上限（0 表示不限制）
	f32 mCouplePullMaxDvPerFrame{ 22.0f };
	/// 绳目标拉力率 k·T·平面距 的惯性时间常数（秒），越大绳力跟上/松开越慢
	f32 mCouplePullInertiaTauSec{ 0.5f };

	/// 绳珠挂点：相对脚原点抬高（世界 Y）
	f32 mRopeVisualAttachY{ 1.75f };
	/// 平面距小于 mCoupleRopeRestLength 时最大下垂量（世界 Y 向下）
	f32 mRopeVisualMaxSag{ 0.55f };
	/// 珠链整体相对挂点连线的额外下移（世界 Y，正值=链更靠下）
	f32 mCoupleRopeBeadWorldYDown{ 0.3f };

	inline static LevelSys::State LevelState = LevelSys::State::Null;

	EntityControlLevel() = default;
	~EntityControlLevel() override;

	void init(gg::Commands& cmd, gg::WorldAdmin& adm) override {
		(void)cmd;
		(void)adm;
		mTutorialStarted = false;
	}

	void update(gg::Commands& cmd, gg::WorldAdmin& adm) override;

	void destroy(gg::Commands& cmd, gg::WorldAdmin& adm) override;

private:
	static EntityControlLevel* s_active;

	void runFrame(gg::Commands& cmd, gg::WorldAdmin& adm);
	void applyCoupleRopePullXz(gg::Querier* q, gg::EntityID heroA, gg::EntityID heroB, f32 dt);
	void cacheCoupleRopeBeadIdsIfNeeded();
	void syncCoupleRopeBeadVisuals(gg::Querier* q, gg::EntityID heroA, gg::EntityID heroB);

	/// Space→1P heroOne；Enter→2P heroTwo
	f32 mBoostFracP1{ 0.0f };
	f32 mBoostFracP2{ 0.0f };

	f32 mSpaceLateralHeldSec{ 0.0f };
	f32 mEnterLateralHeldSec{ 0.0f };

	/// 绳松紧张力 0～1：松绳时缓降，平面距≥rest 时拉回 1
	f32 mCoupleTension01{ 1.0f };
	/// 绳拉力率平滑值（向 k·T·平面距 收敛），仅用于双人拉拢
	f32 mCoupleSmoothedPullPerSec{ 0.0f };
	/// 区块测试教学：离开初始区块后置 true，恢复完整跑酷逻辑。
	bool mTutorialStarted{ false };

	gg::EntityID mCoupleRopeBeadIds[kCoupleRopeBeadCount]{};
	bool mCoupleRopeBeadIdsReady{ false };
};

void EntityControlMust();
void ff_pin_entity_control_level_tu();
