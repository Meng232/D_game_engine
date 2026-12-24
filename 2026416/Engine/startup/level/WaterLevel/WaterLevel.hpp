#pragma once

#include "../../src/globalAllocation/globalAllocation.h"
#include "../../src/RenderCore/renderCore.h"
#include "../../src/globalAllocation/levelBase/mixin/timerMixin.hpp"
#include "../../src/globalAllocation/levelBase/mixin/overlayMixin.hpp"
#include "../../../ff/material/ShaderMaterial.h"
#include "../../../ff/objects/mesh.h"

/**
 * TwoLevel：与 animation 同款雨盒（Box + animation_rain_box），挂在 game 场景下；
 * 每帧只把世界位置对齐 Main 相机，旋转固定（不跟相机转），避免世界雨场在旋转壳上拧成 C 形。
 */
class WaterLevel : public LevelBase, public TimerMixin, public RC::OverlayMixin<WaterLevel> {
public:
	inline static LevelSys::State LevelState = LevelSys::State::Null;

	WaterLevel() = default;
	~WaterLevel() override = default;

	void init(gg::Commands& cmd, gg::WorldAdmin& adm) override;
	void update(gg::Commands& cmd, gg::WorldAdmin& adm) override;
	void destroy(gg::Commands& cmd, gg::WorldAdmin& adm) override;

	ff::Scene::Ptr mScene{ nullptr };
	ff::Camera::Ptr mCamera{ nullptr };

private:
	void removeRainBox();
	void ensureRainBox();
	void syncRainBoxToCamera();

	ff::Mesh::Ptr mRainBox{ nullptr };
	ff::ShaderMaterial::Ptr mRainMaterial{ nullptr };
	f64 mRainTime{ 0.0 };
};

void ff_pin_water_level_tu();
