#pragma once

#include "../../src/globalAllocation/globalAllocation.h"
#include "../../src/component/sceneSystem.h"
#include "../../src/RenderCore/renderCore.h"
#include "../Component/Phycically/PhysicsAabb.hpp"
#include "../MapLevel/MapLevel.hpp"

/// 创建光与双主角；TwoLevel::registerEntity(名字, id) 写入名→槽（供其它系统 TwoLevel::entityPtr 查）。
class EntityCreateLevel : public LevelBase {
public:
	inline static LevelSys::State LevelState = LevelSys::State::Null;

	EntityCreateLevel() = default;
	~EntityCreateLevel() override = default;

	/// 生成可操控主角；idleAnimPhase 为待机动画时间相位；heroAabb 为相对 Position 的 AABB（用于检测，与是否可推无关）。
	static gg::EntityID spawnHeroAt(gg::Commands& cmd, f32 x, f32 y, f32 z, f32 idleAnimPhase = 0.0f,
		const PhysicsAabb& heroAabb = PhysicsAabb{ -0.9f, 0.0f, -0.9f, 0.9f, 3.6f, 0.9f });

	/// 2P：personTwoP2.glb，动画索引见 AnimationLevel::mP2Stop / mP2Run / mP2Walk
	static gg::EntityID spawnHeroTwoAt(gg::Commands& cmd, f32 x, f32 y, f32 z, f32 idleAnimPhase = 0.0f,
		const PhysicsAabb& heroAabb = PhysicsAabb{ -0.99f, 0.0f, -0.99f, 0.99f, 3.51f, 0.99f });

	void init(gg::Commands& cmd, gg::WorldAdmin& adm) override;

	void update(gg::Commands& cmd, gg::WorldAdmin& adm) override {
		(void)cmd;
		(void)adm;
	}

	void destroy(gg::Commands& cmd, gg::WorldAdmin& adm) override {
		(void)cmd;
		(void)adm;
	}
};

REGISTER_LEVEL(EntityCreateLevel);
