#pragma once

#include "../../src/globalAllocation/globalAllocation.h"
#include "../../src/RenderCore/renderCore.h"
#include "../../src/globalAllocation/levelBase/mixin/timerMixin.hpp"
#include "../../../ff/material/ShaderMaterial.h"
#include "../../../ff/objects/mesh.h"

#include <optional>
#include <string>
#include <vector>

/**
 * TwoLevel 激活后：剧情半透明图 overlay。
 * 须继承 RC::OverlayMixin<本类>：registerLevel 时会 createLayer<本类>()，与 RC::RenderObject(this) 使用同一 OverlayLayerIdGen，不可再建 ExchangeStoryOverlayTag 之类另一套层。
 * init 里 activateOverlay()；弹窗实体用 RC::RenderObject(this) 指向本关 overlay。
 */
class ExchangeStoryLevel : public LevelBase, public TimerMixin, public RC::OverlayMixin<ExchangeStoryLevel> {
public:
	inline static LevelSys::State LevelState = LevelSys::State::Null;

	ExchangeStoryLevel() = default;
	~ExchangeStoryLevel() override = default;

	void init(gg::Commands& cmd, gg::WorldAdmin& adm) override;
	void update(gg::Commands& cmd, gg::WorldAdmin& adm) override;
	void destroy(gg::Commands& cmd, gg::WorldAdmin& adm) override;


	inline static ff::Scene::Ptr mScene{ nullptr };
	inline static ff::Camera::Ptr mCamera{ nullptr };

private:
	void removeStoryPlane();
	void spawnStoryPlane(const std::string& texturePath);
	static std::optional<u32> storySlideIndexAtTime(f64 t);
	static std::string storyTexturePathForSlide(u32 slideIndex);

	ff::Mesh::Ptr mStoryPlane{ nullptr };
	ff::Mesh::Ptr mRainWaterPlane{ nullptr };
	ff::ShaderMaterial::Ptr mRainWaterMaterial{ nullptr };
	f64 mStoryClock{ 0.0 };
	f64 mRainWaterTime{ 0.0 };
	std::optional<u32> mLastStorySlide{};

	void ensureRainWaterPlane();
	void updateRainWaterPlane(gg::WorldAdmin& adm);
	void removeRainWaterPlane();
};

void ff_pin_exchange_story_level_tu();
