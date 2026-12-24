#include "WaterLevel.hpp"

#include "../../src/RenderCore/renderCore.h"
#include "gameCore.h"

#include "../../../ff/geometries/boxGeometry.h"
#include "../../../ff/loader/textureLoader.h"
#include "../../../ff/material/ShaderMaterial.h"
#include "../../../ff/objects/mesh.h"

#include <any>
#include <cmath>

#include <glm/glm.hpp>

namespace {

/// 与 animation 一致：BoxGeometry(1,1,1) 再整体 scale
constexpr f32 kRainBoxBase = 1.0f;
/// 调大：包围相机范围更大；略增便于雨丝覆盖视野
constexpr f32 kRainBoxScale = 1.32f;
/// 相对相机世界位置的偏移（米）
constexpr f32 kRainBoxWorldOfsX = 0.0f;
constexpr f32 kRainBoxWorldOfsY = 0.0f;
constexpr f32 kRainBoxWorldOfsZ = 0.0f;

} // namespace

void WaterLevel::syncRainBoxToCamera() {
	if (!mRainBox || !mCamera)
		return;
	mCamera->updateWorldMatrix(true, false);
	const glm::vec3 cp = mCamera->getWorldPosition();
	mRainBox->setPosition(cp.x + kRainBoxWorldOfsX, cp.y + kRainBoxWorldOfsY, cp.z + kRainBoxWorldOfsZ);
	mRainBox->setQuaternion(0.0f, 0.0f, 0.0f, 1.0f);
}

void WaterLevel::removeRainBox() {
	if (!mRainBox)
		return;
	mRainBox->removeFromParent();
	mRainBox = nullptr;
	mRainMaterial = nullptr;
}

void WaterLevel::ensureRainBox() {
	if (mRainBox || !mCamera || !mScene)
		return;

	ff::BoxGeometry::Ptr geo = ff::BoxGeometry::create(kRainBoxBase, kRainBoxBase, kRainBoxBase, 1u, 1u, 1u);
	ff::Texture::Ptr rainNoise = ff::TextureLoader::load("assets/textures/rain_noise_rgb.png");
	mRainMaterial = ff::ShaderMaterial::create(
		"assets/shaders/animation_rain_box.vert",
		"assets/shaders/animation_rain_box.frag");
	mRainMaterial->setShaderUniforms("uTime", 0.0f);
	mRainMaterial->setShaderUniforms("uRainColor", glm::vec3(0.58f, 0.74f, 1.0f));
	mRainMaterial->setShaderUniforms("uIntensity", 1.05f);
	mRainMaterial->setShaderUniforms("uWind", glm::vec2(0.22f, 0.04f));
	mRainMaterial->setShaderUniforms("uSpatialScale", 1.48f);
	mRainMaterial->setShaderUniforms("uRainCoordSpace", 0.0f);
	mRainMaterial->setShaderUniforms("uRainPlaneSize", glm::vec2(1.0f, 1.0f));
	mRainMaterial->setShaderUniforms("uFallTimeScale", 1.0f);
	mRainMaterial->setShaderUniforms("uNoiseTex", std::any(rainNoise));
	mRainMaterial->mTransparent = true;
	mRainMaterial->mOpacity = 0.96f;
	mRainMaterial->setShaderUniforms("opacity", mRainMaterial->mOpacity);
	mRainMaterial->mDepthTest = true;
	mRainMaterial->mDepthWrite = true;
	// 相机在盒内，需双面；animation 从外面看用 FrontSide
	mRainMaterial->mSide = ff::Side::DoubleSide;

	mRainBox = ff::Mesh::create(geo, std::static_pointer_cast<ff::Material>(mRainMaterial));
	mScene->addChild(mRainBox);
	mRainBox->setScale(kRainBoxScale, kRainBoxScale, kRainBoxScale);
	mRainBox->setQuaternion(0.0f, 0.0f, 0.0f, 1.0f);
	syncRainBoxToCamera();
}

void WaterLevel::init(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)cmd;
	(void)adm;

	auto renderCore = RC::RenderCore::getInstance();
	auto vs = renderCore->getVirtualSceneManager();
	if (!vs) {
		assert(((void)"WaterLevel: VirtualSceneManager null", false));
		return;
	}

	auto cameraInfo = vs->getCamera("Main");
	auto sceneInfo = vs->getScene("game");
	if (!cameraInfo || !cameraInfo->camera || !sceneInfo || !sceneInfo->scene) {
		assert(((void)"WaterLevel: Main camera or game scene missing", false));
		return;
	}

	mCamera = cameraInfo->camera;
	mScene = sceneInfo->scene;

	ff::Object3D::Ptr parent = mCamera->getParent();
	const bool neededCameraReparent = (parent.get() != mScene.get());
	if (neededCameraReparent) {
		if (parent)
			mCamera->removeFromParent();
		mScene->addChild(mCamera);
	}

	mRainTime = 0.0;
	removeRainBox();
	ensureRainBox();
}

void WaterLevel::update(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)cmd;
	(void)adm;

	f64 dt = getLastFrameTime();
	if (!std::isfinite(dt) || dt < 0.0)
		dt = 0.0;
	else if (dt > 0.25)
		dt = 0.25;
	mRainTime += dt;

	if (mRainMaterial) {
		mRainMaterial->setShaderUniforms("uTime", static_cast<f32>(mRainTime));
		mRainMaterial->setShaderUniforms("opacity", mRainMaterial->mOpacity);
	}
	syncRainBoxToCamera();
}

void WaterLevel::destroy(gg::Commands& cmd, gg::WorldAdmin& adm) {
	(void)cmd;
	(void)adm;
	removeRainBox();
	mRainTime = 0.0;
}

void ff_pin_water_level_tu() {}

REGISTER_LEVEL(WaterLevel);
