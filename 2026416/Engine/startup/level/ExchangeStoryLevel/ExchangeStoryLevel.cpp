#include "ExchangeStoryLevel.hpp"

#include "../TwoLevel/TwoLevel.hpp"
#include "../TestMapLoadLevel/TestMapLoadLevel.hpp"
#include "../../src/component/basisComponent.h"
#include "../../src/RenderCore/renderCore.h"
#include "gameCore.h"

#include "../../../ff/geometries/planeGeometry.h"
#include "../../../ff/loader/textureLoader.h"
#include "../../../ff/material/meshBasicMaterial.h"
#include "../../../ff/objects/mesh.h"

#include <any>
#include <cmath>
#include <string>

#include <glm/glm.hpp>

namespace {

constexpr const char* kExchanceDir = "assets/TwoLevel/textures/exchance/";

/// 进入关卡后多久出现第一张图
constexpr f64 kFirstSlideAtSec = 3.0;
/// 每张图显示时长（含第一张、第二张）；three / four 也各显示此时长
constexpr f64 kSlideDurationSec = 6.0;
/// three 与 four 之间冷却（three 播完到 four 前、four 播完到下一轮 three 前各一段）
constexpr f64 kThreeFourCooldownSec = 25.0;

constexpr f32 kPlaneW = 7.5f;
constexpr f32 kPlaneH = 5.0f;
constexpr f32 kPlaneLocalX = -2.0f;
constexpr f32 kPlaneLocalY = -1.0f;
constexpr f32 kPlaneLocalZ = -5.0f;

/// 跟随角色的「地面积水」平面：世界 Y 固定，XZ 跟人物
constexpr f32 kRainWaterY = -1.0f;
constexpr f32 kRainWaterSizeW = 260.0f;
constexpr f32 kRainWaterSizeH = 260.0f;

} // namespace

std::string ExchangeStoryLevel::storyTexturePathForSlide(u32 slideIndex) {
	static const char* stems[] = { "one", "two", "three", "four" };
	if (slideIndex >= 4u) {
		assert(((void)"ExchangeStoryLevel: slide index out of range (only one..four)", false));
		return std::string(kExchanceDir) + "four.png";
	}
	return std::string(kExchanceDir) + stems[slideIndex] + ".png";
}

std::optional<u32> ExchangeStoryLevel::storySlideIndexAtTime(f64 t) {
	const f64 d = kSlideDurationSec;
	if (t < kFirstSlideAtSec)
		return std::nullopt;
	if (t < kFirstSlideAtSec + d)
		return 0u;
	if (t < kFirstSlideAtSec + 2.0 * d)
		return 1u;
	// one、two 之后：three 显示 d 秒 → 冷却 cool → four 显示 d 秒 → 冷却 cool → 循环
	const f64 loopOrigin = kFirstSlideAtSec + 2.0 * d;
	const f64 inLoop = t - loopOrigin;
	const f64 cool = kThreeFourCooldownSec;
	const f64 period = d + cool + d + cool;
	f64 phase = std::fmod(inLoop, period);
	if (phase < 0.0)
		phase += period;
	if (phase < d)
		return 2u;
	if (phase < d + cool)
		return std::nullopt;
	if (phase < d + cool + d)
		return 3u;
	return std::nullopt;
}

void ExchangeStoryLevel::removeStoryPlane() {
	if (!mStoryPlane)
		return;
	mStoryPlane->removeFromParent();
	mStoryPlane = nullptr;
}

void ExchangeStoryLevel::removeRainWaterPlane() {
	if (!mRainWaterPlane)
		return;
	mRainWaterPlane->removeFromParent();
	mRainWaterPlane = nullptr;
	mRainWaterMaterial = nullptr;
}

void ExchangeStoryLevel::ensureRainWaterPlane() {
	if (mRainWaterPlane || !mScene)
		return;
	// 与 examples/animation.cpp 一致：water shader 用法线贴图扰动 + uTime 滚动，勿当 MeshBasic 漫反射
	ff::PlaneGeometry::Ptr geo = ff::PlaneGeometry::create(kRainWaterSizeW, kRainWaterSizeH, 32.0f, 32.0f);
	ff::Texture::Ptr waterNorm = ff::TextureLoader::load("assets/textures/water_ripple_normal.png");
	mRainWaterMaterial = ff::ShaderMaterial::create("assets/shaders/water.vert", "assets/shaders/water.frag");
	mRainWaterMaterial->setShaderUniforms("uTime", 0.0f);
	mRainWaterMaterial->setShaderUniforms("uWaveStrength", 0.04f);
	mRainWaterMaterial->setShaderUniforms("uNormalMap", std::any(waterNorm));
	// 稍微压暗一点深浅水颜色
	mRainWaterMaterial->setShaderUniforms("uDeepColor", glm::vec3(0.01f, 0.04f, 0.08f));
	mRainWaterMaterial->setShaderUniforms("uShallowColor", glm::vec3(0.06f, 0.25f, 0.32f));
	mRainWaterMaterial->setShaderUniforms("uFresnelPow", 4.0f);
	mRainWaterMaterial->setShaderUniforms("uSpecIntensity", 0.55f);
	mRainWaterMaterial->setShaderUniforms("uTile", 2.5f);
	mRainWaterMaterial->mTransparent = true;
	mRainWaterMaterial->mDepthWrite = false;
	mRainWaterMaterial->mSide = ff::Side::DoubleSide;
	mRainWaterPlane = ff::Mesh::create(geo, std::static_pointer_cast<ff::Material>(mRainWaterMaterial));
	mRainWaterPlane->rotateX(-90.0f);
	mRainWaterPlane->setPosition(0.0f, kRainWaterY, 0.0f);
	mScene->addChild(mRainWaterPlane);
}

void ExchangeStoryLevel::updateRainWaterPlane(gg::WorldAdmin& adm) {
	if (!mRainWaterPlane)
		return;
	if (mRainWaterMaterial)
		mRainWaterMaterial->setShaderUniforms("uTime", static_cast<f32>(mRainWaterTime));
	auto* q = adm.querier;
	if (!q)
		return;
	gg::EntityID* pA = TwoLevel::entityPtr("heroOne");
	if (!pA || !*pA || !q->isHasComponent<Position>(*pA))
		return;
	const gm::vec3 pa = q->getComponent<Position>(*pA)->getPosition();
	f32 x = pa[0];
	f32 z = pa[2];
	if (gg::EntityID* pB = TwoLevel::entityPtr("heroTwo"); pB && *pB && q->isHasComponent<Position>(*pB)) {
		const gm::vec3 pb = q->getComponent<Position>(*pB)->getPosition();
		x = (pa[0] + pb[0]) * 0.5f;
		z = (pa[2] + pb[2]) * 0.5f;
	}
	mRainWaterPlane->setPosition(x, kRainWaterY, z);
}

void ExchangeStoryLevel::spawnStoryPlane(const std::string& texturePath) {
	if (!mCamera)
		return;
	removeStoryPlane();

	ff::PlaneGeometry::Ptr plane = ff::PlaneGeometry::create(kPlaneW, kPlaneH, 1, 1);
	ff::MeshBasicMaterial::Ptr material = ff::MeshBasicMaterial::create();
	material->mDiffuseMap = ff::TextureLoader::load(texturePath);
	material->mTransparent = true;
	material->mDepthTest = false;
	material->mDepthWrite = false;

	mStoryPlane = ff::Mesh::create(plane, material);
	mStoryPlane->setScale(1.0f, 1.0f, 1.0f);
	mCamera->addChild(mStoryPlane);
	// 默认剧情图片位置；胜利图稍微往右、往上偏移
	f32 px = kPlaneLocalX;
	f32 py = kPlaneLocalY;
	if (texturePath.find("success") != std::string::npos) {
		px += 2.0f;
		py += 2.0f;
	}
	mStoryPlane->setPosition(px, py, kPlaneLocalZ);
}

void ExchangeStoryLevel::init(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)cmd;
	(void)adm;

	auto renderCore = RC::RenderCore::getInstance();
	auto vs = renderCore->getVirtualSceneManager();
	if (!vs) {
		assert(((void)"ExchangeStoryLevel: VirtualSceneManager null", false));
		return;
	}

	auto cameraInfo = vs->getCamera("Main");
	auto sceneInfo = vs->getScene("game");
	if (!cameraInfo || !cameraInfo->camera || !sceneInfo || !sceneInfo->scene) {
		assert(((void)"ExchangeStoryLevel: Main camera or game scene missing", false));
		return;
	}

	mCamera = cameraInfo->camera;
	mScene = sceneInfo->scene;

	mScene->addChild(mCamera);

	mStoryClock = 0.0;
	mRainWaterTime = 0.0;
	mLastStorySlide.reset();
	removeStoryPlane();
	ensureRainWaterPlane();
}

void ExchangeStoryLevel::update(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)cmd;

	// 胜利后：停止时间推进与雨水更新，只渲染胜利图片
	if (TestMapLoadLevel::isGameVictory()) {
		if (!mStoryPlane) {
			spawnStoryPlane("assets/TwoLevel/textures/success.png");
		}
		return;
	}

	f64 dt = getLastFrameTime();
	if (!std::isfinite(dt) || dt < 0.0)
		dt = 0.0;
	else if (dt > 0.25)
		dt = 0.25;

	mStoryClock += dt;
	mRainWaterTime += dt;

	updateRainWaterPlane(adm);

	const std::optional<u32> want = storySlideIndexAtTime(mStoryClock);
	if (want != mLastStorySlide) {
		removeStoryPlane();
		if (want.has_value())
			spawnStoryPlane(storyTexturePathForSlide(want.value()));
		mLastStorySlide = want;
	}
}

void ExchangeStoryLevel::destroy(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)cmd;
	(void)adm;
	removeStoryPlane();
	removeRainWaterPlane();
	mLastStorySlide.reset();
	mStoryClock = 0.0;
	mRainWaterTime = 0.0;
}

void ff_pin_exchange_story_level_tu() {}

REGISTER_LEVEL(ExchangeStoryLevel);
