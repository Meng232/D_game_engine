#pragma once

#include "../../src/globalAllocation/globalAllocation.h"
#include "../../src/RenderCore/renderCore.h"
#include "../../src/globalAllocation/levelBase/mixin/timerMixin.hpp"
#include "../../../ff/material/meshBasicMaterial.h"
#include "../../../ff/objects/mesh.h"

#include <array>
#include <memory>

/**
 * 积分 HUD：数字平面挂在 game 的 ff::Scene 根下（与 ECS 角色同场景树），每帧用 Main 相机世界矩阵同步位姿，等同相机局部 HUD。
 * 由 TwoLevel::init 置为 WaitActive；常量见 GradeLevel.cpp 顶部。
 */
class GradeLevel : public LevelBase, public TimerMixin {
public:
	inline static LevelSys::State LevelState = LevelSys::State::Null;

	GradeLevel() = default;
	~GradeLevel() override = default;

	void init(gg::Commands& cmd, gg::WorldAdmin& adm) override;
	void update(gg::Commands& cmd, gg::WorldAdmin& adm) override;
	void destroy(gg::Commands& cmd, gg::WorldAdmin& adm) override;

	ff::Scene::Ptr mScene{ nullptr };
	ff::Camera::Ptr mCamera{ nullptr };

private:
	bool tryResolveHudContext();
	void removeDigitPlanes();
	void ensureDigitPlanes();
	void syncHudMeshesToCamera();
	void refreshDisplayedScore();
	static int computeScoreFromZ(f32 startZ, f32 currentZ);

	std::array<ff::Texture::Ptr, 10> mDigitTextures{};
	std::array<ff::MeshBasicMaterial::Ptr, 3> mDigitMaterials{};
	std::array<ff::Mesh::Ptr, 3> mDigitMeshes{};

	bool mHasStartZ{ false };
	f32 mStartZ{ 0.0f };
	int mLastDisplayedScore{ -1 };
};

void ff_pin_grade_level_tu();
