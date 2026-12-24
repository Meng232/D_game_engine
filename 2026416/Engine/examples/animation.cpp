 #include "../ff/global/base.h"
#include "../ff/core/attribute.h"
#include "../ff/core/geometry.h"
#include "../ff/core/object3D.h"
#include "../ff/objects/mesh.h"
#include "../ff/scene/scene.h"
#include "../ff/camera/perspectiveCamera.h"
#include "../ff/camera/orthographicCamera.h"
#include "../ff/cameraControl/gameCameraControl.h"
#include "../ff/render/renderer.h"
#include "../ff/material/meshBasicMaterial.h"
#include "../ff/material/meshPhongMaterial.h"
#include "../ff/material/meshPbrMaterial.h"
#include "../ff/material/ShaderMaterial.h"
#include "../ff/material/depthMaterial.h"
#include "../ff/loader/textureLoader.h"
#include "../ff/loader/cubeTextureLoader.h"
#include "../ff/geometries/boxGeometry.h"
#include "../ff/lights/directionalLight.h"
#include "../ff/lights/ambientLight.h"
#include "../ff/render/renderTarget.h"
#include "../ff/geometries/planeGeometry.h"
#include "../ff/tools/timer.h"
#include "../ff/math/interpolants/linearInterpolant.h"
#include "../ff/loader/assimpLoader.h"
#include "../ff/animation/animationAction.h"
#include "../ff/tools/timer.h"
#include "../ff/log/debugLog.h"
#include "../ff/camera/orthographicCamera.h"
#include "../ff/cameraControl/surroundCameraControl.h"

#include <any>
#include <iostream>
#include <string>
#include <vector>

#include <glm/glm.hpp>

using namespace ff;

/// 递归打印场景里每个可绘制物体的材质类型，便于确认是否走 PBR（Assimp 按 glTF/因子判定）。
static void logSceneMaterials(const Object3D::Ptr& node, const char* tag, int depth = 0) {
	if (!node)
		return;
	const std::string pad(static_cast<size_t>(depth) * 2u, ' ');
	if (node->mIsRenderableObject) {
		auto ro = std::static_pointer_cast<RenderableObject>(node);
		Material::Ptr mat = ro->getMaterial();
		if (mat) {
			std::cout << pad << "[" << tag << "] material: " << mat->getType();
			if (mat->mIsMeshPbrMaterial) {
				auto pbr = std::static_pointer_cast<MeshPbrMaterial>(mat);
				std::cout << "  | PBR roughness=" << pbr->mRoughness
					<< " | maps: diffuse=" << (pbr->mDiffuseMap ? "Y" : "N")
					<< " normal=" << (pbr->mNormalMap ? "Y" : "N")
					<< " roughness=" << (pbr->mRoughnessMap ? "Y" : "N");
			}
			else if (mat->mIsMeshPhongMaterial) {
				std::cout << "  | Phong (非内置 PBR 管线)";
			}
			std::cout << std::endl;
		}
	}
	for (const auto& child : node->getChildren())
		logSceneMaterials(child, tag, depth + 1);
}

//场景
Scene::Ptr	scene = nullptr;

//地板平面
Mesh::Ptr	plane = nullptr;
/// hy 街景模型下方的接收阴影地面（与 hy 同 XZ，略低于其原点）
Mesh::Ptr	hyShadowPlane = nullptr;

//平行光
DirectionalLight::Ptr directionalLight = nullptr;

//相机相关
Camera::Ptr camera = nullptr;

//SurroundCameraControl::Ptr cameraControl = nullptr;
GameCameraControl::Ptr cameraControl = nullptr;

// 动画相关：左侧/一侧 = 片段间线性混合；另一侧 = 同模型硬切（animationTT 式，无混合），便于对比
Timer::Ptr	timer = Timer::create();
AssimpResult::Ptr model = nullptr;
AssimpResult::Ptr modelNoBlend = nullptr;

static constexpr const char* kFinalFinalModelPath = "assets/models/finalfinal.glb";
/// 并排间距（世界 X）：左侧为线性混合，右侧为硬切
static constexpr float kCompareModelSpacing = 2.8f;

/// finalfinal 只播 **两条** 动画，与 animationTT + robot2 时「只用到两条」对齐；J 键在这两条之间循环。
/// 下标对应启动时控制台 **`[i] 动画名`**。若踢腿/错动作仍在，把这里改成正确的两个 `i`（顺序 = J 键切换顺序）。
/// 若需临时恢复「播放文件内全部片段」，改为 `.clear()` 留空即可。
static std::vector<size_t> gRobotAnimSourceWhitelist = { 0, 1 };

static std::vector<AnimationAction::Ptr> gPlayableActions;
static std::vector<AnimationAction::Ptr> gPlayableActionsNoBlend;

static size_t robotAnimIndex = 0;
static float gRobotAnimSpeed = 0.3f;
/// 片段切换时与上一段动画混合的时长（秒），对应 AnimationAction::mMixDurationSeconds
static constexpr float kAnimCrossfadeSeconds = 0.35f;

template<typename FillVec>
static void fillPlayableFromWhitelist(AssimpResult::Ptr m, FillVec& outVec) 
{
	outVec.clear();
	if (!m || m->mActions.empty())
		return;
	const size_t total = m->mActions.size();
	if (gRobotAnimSourceWhitelist.empty()) {
		for (size_t i = 0; i < total; ++i) {
			if (m->mActions[i])
				outVec.push_back(m->mActions[i]);
		}
	} else {
		for (size_t si : gRobotAnimSourceWhitelist) {
			if (si < total && m->mActions[si])
				outVec.push_back(m->mActions[si]);
			else
				std::cerr << "[anim] 白名单下标无效，已跳过: " << si << std::endl;
		}
	}
}

static void rebuildPlayableActions() {
	fillPlayableFromWhitelist(model, gPlayableActions);
	if (!model || model->mActions.empty())
		return;
	if (gRobotAnimSourceWhitelist.empty()) {
		std::cout << "[anim] 白名单为空：使用全部片段，共 " << gPlayableActions.size() << " 个（同 animationTT）" << std::endl;
	} else {
		std::cout << "[anim] 白名单播放 " << gPlayableActions.size() << " 个片段，源下标: ";
		for (size_t k = 0; k < gRobotAnimSourceWhitelist.size(); ++k) {
			if (k) std::cout << ",";
			std::cout << gRobotAnimSourceWhitelist[k];
		}
		std::cout << std::endl;
	}

	fillPlayableFromWhitelist(modelNoBlend, gPlayableActionsNoBlend);
	if (gPlayableActions.size() != gPlayableActionsNoBlend.size())
		std::cerr << "[anim] 警告：两份模型可播片段数量不一致" << std::endl;
}

/// animationTT 式：停掉该实例全部 clip 后直接播目标段，无 setAccidentAnimation / 无片段间混合
static void activateRobotClipOnNoBlend(size_t& outIndex, size_t idx, float speed) {
	if (gPlayableActionsNoBlend.empty() || !modelNoBlend)
		return;
	const size_t n = gPlayableActionsNoBlend.size();
	if (n == 0)
		return;
	const size_t newIdx = idx % n;
	for (auto& a : modelNoBlend->mActions) {
		if (a) {
			a->clearAccidentAnimation();
			a->stop();
		}
	}
	if (auto a = gPlayableActionsNoBlend[newIdx]) {
		a->mSpeed = speed;
		a->play(true);
	}
	outIndex = newIdx;
}

static void activateRobotClipOn(size_t& outIndex, size_t idx, float speed) {
	if (gPlayableActions.empty())
		return;
	const size_t n = gPlayableActions.size();
	const size_t newIdx = idx % n;
	const size_t oldIdx = outIndex;

	auto newAction = gPlayableActions[newIdx];
	if (!newAction)
		return;

	auto oldAction = (oldIdx < n) ? gPlayableActions[oldIdx] : nullptr;
	const bool useBlend =
		(newIdx != oldIdx) && oldAction && oldAction->mRunning;

	if (useBlend) {
		for (size_t i = 0; i < n; ++i) {
			if (i == oldIdx)
				continue;
			if (auto a = gPlayableActions[i]) {
				a->clearAccidentAnimation();
				a->stop();
			}
		}
		if (model) {
			for (auto& a : model->mActions) {
				if (!a)
					continue;
				if (oldAction && a.get() == oldAction.get())
					continue;
				if (a.get() == newAction.get())
					continue;
				a->clearAccidentAnimation();
				a->stop();
			}
		}
		newAction->clearAccidentAnimation();
		newAction->setAccidentAnimation(oldAction);
		newAction->setMixDurationSeconds(kAnimCrossfadeSeconds);
		// 片段间旋转用 slerp（默认 false）；勿开 NLerp，否则四元数易走「远路」导致腿/臂阶段性扭曲
		newAction->setLinearQuaternionClipCrossfade(false);
		newAction->mSpeed = speed;
		newAction->play(true);
		outIndex = newIdx;
		return;
	}

	if (model) {
		for (auto& a : model->mActions) {
			if (a) {
				a->clearAccidentAnimation();
				a->stop();
			}
		}
	}
	newAction->mSpeed = speed;
	newAction->play(true);
	outIndex = newIdx;
}

static void activateRobotClipPair(size_t idx) {
	activateRobotClipOn(robotAnimIndex, idx, gRobotAnimSpeed);
	activateRobotClipOnNoBlend(robotAnimIndex, idx, gRobotAnimSpeed);
}

static void advanceRobotClip() {
	if (gPlayableActions.empty())
		return;
	const size_t n = gPlayableActions.size();
	const size_t nextIdx = (robotAnimIndex + 1u) % n;
	activateRobotClipOn(robotAnimIndex, nextIdx, gRobotAnimSpeed);
	activateRobotClipOnNoBlend(robotAnimIndex, nextIdx, gRobotAnimSpeed);
	if (robotAnimIndex < gPlayableActions.size() && gPlayableActions[robotAnimIndex]) {
		std::cout << "[anim] 线性混合侧 clip " << robotAnimIndex << " / " << n
			  << "  " << gPlayableActions[robotAnimIndex]->mName << std::endl;
		std::cout << "[anim] 硬切对比侧 同片段（无混合）" << std::endl;
	}
}

// 自定义 shader 测试：每帧更新 uTime
ShaderMaterial::Ptr gCustomBoxMaterial = nullptr;
ShaderMaterial::Ptr gWaterMaterial = nullptr;
ShaderMaterial::Ptr gRainMaterial = nullptr;

static void onMouseMove(double xpos, double ypos) {
	cameraControl->onMouseMove(xpos, ypos);
}

static void onMouseAction(MouseAction mouseAction) {
	cameraControl->onMouseAction(mouseAction);
}

static void onKeyboardAction(KeyBoardState act) {
	cameraControl->onKeyboard(act);
	if (act.test(JKey)) {
		std::cout << "[提示] J：两侧同步切换片段（左/一侧=线性混合，另一侧=硬切）" << std::endl;
		advanceRobotClip();
	}
}

void onResize(int width, int height) {
}
Texture::Ptr cubeTexture = nullptr;
Scene::Ptr makeScene() {
	Scene::Ptr scene = Scene::create();

	//创建地板平面的Geometry
	auto planeGeometry = PlaneGeometry::create(8.0, 8.0, 1, 1);

	//需要接受光照，并且需要接受模型的阴影
	MeshPhongMaterial::Ptr phongMaterial = MeshPhongMaterial::create();

	Texture::Ptr textureOne = TextureLoader::load("assets/textures/skybox/back.jpg");

	phongMaterial->mDiffuseMap = textureOne;
	phongMaterial->mTransparent = true;

	//phongMaterial->mSide = Side::FrontSide;//只渲染正面

	//生成地板平面
	plane = Mesh::create(planeGeometry, phongMaterial);
	plane->setScale(0.5, 0.5, 0.5);
	//plane->rotateX(-90.0f);
	plane->setPosition(0.0, 0.0, 0.0);
	//scene->addChild(plane);

	// 自定义 shader 箱子（.vert / .frag，由 ShaderIncludeLoader 按路径读取；首行需自带 #version）
	Geometry::Ptr box = BoxGeometry::create(1.0, 1.0, 1.0);
	gCustomBoxMaterial = ShaderMaterial::create(
		"assets/shaders/animation_box.vert",
		"assets/shaders/animation_box.frag");
	gCustomBoxMaterial->setShaderUniforms("uTint", glm::vec3(0.25f, 0.85f, 1.0f));
	gCustomBoxMaterial->setShaderUniforms("uTime", 0.0f);
	// 若要让自定义 shader 箱子半透明：frag 里 fragColor.a < 1，并设 mTransparent=true（及可选 mDepthWrite=false）
	auto boxMesh = Mesh::create(box, std::static_pointer_cast<Material>(gCustomBoxMaterial));
	boxMesh->setPosition(2.0, 0.5, 0.0);
	scene->addChild(boxMesh);

	// 暴雨 shader 演示：箱体表面多层斜向雨线（assets/textures/rain_noise_rgb.png 为程序生成的 RGB 噪声）
	Texture::Ptr rainNoise = TextureLoader::load("assets/textures/rain_noise_rgb.png");
	gRainMaterial = ShaderMaterial::create(
		"assets/shaders/animation_rain_box.vert",
		"assets/shaders/animation_rain_box.frag");
	gRainMaterial->setShaderUniforms("uTime", 0.0f);
	gRainMaterial->setShaderUniforms("uRainColor", glm::vec3(0.58f, 0.74f, 1.0f));
	gRainMaterial->setShaderUniforms("uIntensity", 1.05f);
	gRainMaterial->setShaderUniforms("uWind", glm::vec2(0.22f, 0.04f));
	gRainMaterial->setShaderUniforms("uSpatialScale", 1.48f);
	gRainMaterial->setShaderUniforms("uRainCoordSpace", 0.0f);
	gRainMaterial->setShaderUniforms("uRainPlaneSize", glm::vec2(1.0f, 1.0f));
	gRainMaterial->setShaderUniforms("uFallTimeScale", 1.0f);
	gRainMaterial->setShaderUniforms("uNoiseTex", std::any(rainNoise));
	gRainMaterial->mTransparent = true;
	gRainMaterial->mOpacity = 0.96f;
	gRainMaterial->setShaderUniforms("opacity", gRainMaterial->mOpacity);
	gRainMaterial->mDepthTest = true;
	//gRainMaterial->mDepthWrite = true;
	gRainMaterial->mSide = Side::FrontSide;
	auto rainDemoBox = Mesh::create(BoxGeometry::create(1.0f, 1.0f, 1.0f), std::static_pointer_cast<Material>(gRainMaterial));
	rainDemoBox->setPosition(-1.75f, 0.55f, 0.0f);
	rainDemoBox->setScale(1.32f, 1.32f, 1.32f);
	scene->addChild(rainDemoBox);

	// 水面：法线贴图 + 时间滚动（assets/textures/water_ripple_normal.png）
	Geometry::Ptr waterGeo = PlaneGeometry::create(14.0f, 14.0f, 32, 32);
	Texture::Ptr waterNorm = TextureLoader::load("assets/textures/water_ripple_normal.png");
	gWaterMaterial = ShaderMaterial::create("assets/shaders/water.vert", "assets/shaders/water.frag");
	gWaterMaterial->setShaderUniforms("uTime", 0.0f);
	gWaterMaterial->setShaderUniforms("uWaveStrength", 0.04f);
	gWaterMaterial->setShaderUniforms("uNormalMap", std::any(waterNorm));
	gWaterMaterial->setShaderUniforms("uDeepColor", glm::vec3(0.02f, 0.08f, 0.14f));
	gWaterMaterial->setShaderUniforms("uShallowColor", glm::vec3(0.12f, 0.45f, 0.55f));
	gWaterMaterial->setShaderUniforms("uFresnelPow", 4.0f);
	gWaterMaterial->setShaderUniforms("uSpecIntensity", 0.55f);
	gWaterMaterial->setShaderUniforms("uTile", 2.5f);
	gWaterMaterial->mTransparent = true;
	//gWaterMaterial->mDepthWrite = false;
	gWaterMaterial->mSide = Side::DoubleSide;
	auto waterMesh = Mesh::create(waterGeo, std::static_pointer_cast<Material>(gWaterMaterial));
	waterMesh->rotateX(-90.0f);
	waterMesh->setPosition(0.0f, -0.35f, 0.0f);
	scene->addChild(waterMesh);

	//球面,天空盒搞定!
	cubeTexture = TextureLoader::load("assets/textures/keyboxUniverse.png");
	scene->mBackground = cubeTexture;

	//lights
	directionalLight = DirectionalLight::create();
	directionalLight->setPosition(4.0f, 4.0f, 4.0f);
	directionalLight->mColor = glm::vec3(1.0f, 1.0f, 1.0f);
	directionalLight->mIntensity = 1.0;
	directionalLight->lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));

	directionalLight->mCastShadow = true;
	directionalLight->mShadow->mMapSize = glm::vec2(2048.0, 2048.0);
	directionalLight->mShadow->mBias = -0.003;
	// 范围需盖住动画区与 hy（约 z=-20），否则远处物体不进阴影贴图、地面接不到影
	directionalLight->mShadow->mCamera = OrthographicCamera::create(-42.0f, 42.0f, -42.0f, 42.0f, -52.0f, 52.0f);


	auto ambientLight = AmbientLight::create();
	ambientLight->mIntensity = 0.2f;

	scene->addChild(directionalLight);
	scene->addChild(ambientLight);

	
	model = AssimpLoader::load(kFinalFinalModelPath);
	modelNoBlend = AssimpLoader::load(kFinalFinalModelPath);

	logSceneMaterials(model->mObject, "finalfinal_blend");
	logSceneMaterials(modelNoBlend->mObject, "finalfinal_noBlend");

	// 线性混合实例（负 X）；硬切对比实例（正 X）
	model->mObject->setPosition(-kCompareModelSpacing * 0.5f, 10.0f, 0.0f);
	model->mObject->setScale(1.0f, 1.0f, 1.0f);
	modelNoBlend->mObject->setPosition(kCompareModelSpacing * 0.5f, 10.0f, 0.0f);
	modelNoBlend->mObject->setScale(1.0f, 1.0f, 1.0f);

	const size_t nRobotAnim = model->mActions.size();
	if (nRobotAnim == 0) {
		std::cerr << "finalfinal: mActions is empty" << std::endl;
	} else {
		std::cout << "robot animation count: " << nRobotAnim << std::endl;
		for (size_t i = 0; i < nRobotAnim; ++i) {
			if (model->mActions[i])
				std::cout << "  [" << i << "] " << model->mActions[i]->mName << std::endl;
		}
	}

	scene->addChild(model->mObject);
	scene->addChild(modelNoBlend->mObject);
	rebuildPlayableActions();
	robotAnimIndex = 0;
	gRobotAnimSpeed = 0.3f;
	activateRobotClipPair(0);

	return scene;
}

int main() {
	try {


		scene = makeScene();

		Renderer::Descriptor rDc;
		rDc.mWidth = 1920;
		rDc.mHeight = 1080;

		camera = PerspectiveCamera::create(0.1, 10000, static_cast<float>(rDc.mWidth) / static_cast<float>(rDc.mHeight), 80.0f);
		camera->setPosition(0 ,0 ,3 ) ; 
		scene->addChild(camera);


		plane->setPosition(0, 0, -5);
		cameraControl = GameCameraControl::create(camera);
		cameraControl->setSpeed(0.1f);

		Renderer::Ptr renderer = Renderer::create(rDc);
		renderer->setMouseActionCallback(onMouseAction);
		renderer->setKeyboardActionCallBack(onKeyboardAction);
		renderer->setFrameSizeCallBack(onResize);
		renderer->setMouseMoveCallBack(onMouseMove);


		auto hyModel = AssimpLoader::load("assets/TwoLevel/models/houseOne/hy.glb");

		hyModel->mObject->setPosition(0, -1.5, -20);
		scene->addChild(hyModel->mObject);

		// hy 下方地面：Phong + 方向光阴影贴图采样，用于展示引擎阴影
		{
			auto hyGroundGeo = PlaneGeometry::create(56.0f, 56.0f, 2, 2);
			auto hyGroundMat = MeshPhongMaterial::create();
			hyGroundMat->mDiffuseMap = nullptr;
			hyGroundMat->mTransparent = false;
			hyGroundMat->mOpacity = 1.0f;
			hyGroundMat->mSide = Side::FrontSide;
			hyGroundMat->mShininess = 8.0f;
			hyShadowPlane = Mesh::create(hyGroundGeo, hyGroundMat);
			hyShadowPlane->rotateX(-90.0f);
			hyShadowPlane->setPosition(0.0f, -1.25f, -20.0f);
			hyShadowPlane->mCastShadow = false;
			scene->addChild(hyShadowPlane);
		}

		float lastTime = timer->elapsed_mill() / 1000.0f;

		auto robotShaderMap = AssimpLoader::load("assets/models/robotbin/robot.gltf");
		robotShaderMap->mObject->setPosition(0, -1, -10);
		scene->addChild(robotShaderMap->mObject);




	    

		Geometry::Ptr guoguo = BoxGeometry::create(5.0f,5.0f,5.0f);
		ShaderMaterial::Ptr guoguoMat = ShaderMaterial::create("assets/shaders/guoguo.vert","assets/shaders/guoguo.frag");
		Mesh::Ptr guoguoMesh = Mesh::create(guoguo, guoguoMat);

		guoguoMesh->setPosition(glm::vec3(0.0f, 0.0f, 0.0f));
		scene->addChild(guoguoMesh);

		float aaaaa = 0.1;
		while (true) {
			aaaaa++;
			//1获取当前程序运行时间
			float currentTime = timer->elapsed_mill() / 1000.0f;

			//2计算当前时间，与上一帧时间的时间差
			float deltaTime = currentTime - lastTime;

			guoguoMat->setShaderUniforms("time", aaaaa);

			//3将当前时间保存在lastTime当中,准备下一帧继续计算
			lastTime = currentTime;

			// 只 update 当前主片段：混合侧由新片段内部推进上一段（accident）；硬切侧仅当前 clip
			if (!gPlayableActions.empty() && robotAnimIndex < gPlayableActions.size()) {
				if (auto cur = gPlayableActions[robotAnimIndex])
					cur->update(deltaTime);
			}
			if (!gPlayableActionsNoBlend.empty() && robotAnimIndex < gPlayableActionsNoBlend.size()) {
				if (auto cur = gPlayableActionsNoBlend[robotAnimIndex])
					cur->update(deltaTime);
			}

			if (gCustomBoxMaterial) {
				gCustomBoxMaterial->setShaderUniforms("uTime", currentTime);
			}
			if (gWaterMaterial) {
				gWaterMaterial->setShaderUniforms("uTime", currentTime);
			}
			if (gRainMaterial) {
				gRainMaterial->setShaderUniforms("uTime", currentTime);
				gRainMaterial->setShaderUniforms("opacity", gRainMaterial->mOpacity);
			}

			cameraControl->update();
			if (!renderer->render(scene, camera)) {
				break;
			}
            
			renderer->swap();

		}
	}
	catch (std::exception e) {
		std::cout << e.what() << std::endl;
	}


	return 0;
}
