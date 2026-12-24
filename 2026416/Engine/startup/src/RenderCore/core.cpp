#include "core.h"
#include "dataConvert.h"
#include <algorithm>
#include <glm/gtc/quaternion.hpp>
#include "../../../ff/loader/textureLoader.h"
#include "../../../ff/loader/cubeTextureLoader.h"

namespace RC {

	// Core::TextureInfo
	u32 Core::TextureInfo::getWidth() const {
		return mTexture ? mTexture->mWidth : 0u;
	}

	u32 Core::TextureInfo::getHeight() const {
		return mTexture ? mTexture->mHeight : 0u;
	}

	// Core::RenderTargetInfo
	Core::RenderTargetInfo::Ptr Core::RenderTargetInfo::create(u32 width, u32 height , u32 sampler) {
		auto p = std::make_shared<RenderTargetInfo>();
		ff::RenderTarget::Options opt;

		opt.mSamples = sampler;

		p->mRenderTarget = ff::RenderTarget::create(width, height, opt);

		return p;
	}

	u32 Core::RenderTargetInfo::getWidth() const 
	{
		return mRenderTarget ? mRenderTarget->getWidth() : 0u;
	}

	u32 Core::RenderTargetInfo::getHeight() const 
	{
		return mRenderTarget ? mRenderTarget->getHeight() : 0u;
	}

	void Core::RenderTargetInfo::setSize(u32 width, u32 height) {
		if (mRenderTarget) mRenderTarget->setSize(width, height);
	}

	Core::TextureInfo::Ptr Core::RenderTargetInfo::getTextureInfo() const {
		if (!mRenderTarget) return nullptr;
		auto ffTex = mRenderTarget->getTexture();
		if (!ffTex) return nullptr;
		auto ti = std::make_shared<TextureInfo>();
		ti->mTexture = ffTex;
		return ti;
	}

	//// Core::blitToScreen（dst 区域保持 FBO aspect，避免拉伸）
	//void Core::blitToScreen(RendererInfo::Ptr renderer, RenderTargetInfo::Ptr rtInfo, const Viewport& vp) {
	//	if (!renderer || !renderer->render || !rtInfo) return;
	//	auto rt = rtInfo->getRenderTarget();
	//	if (!rt) return;
	//	u32 rtW = rtInfo->getWidth(), rtH = rtInfo->getHeight();
	//	if (rtW == 0 || rtH == 0) return;
	//	f32 aspect = static_cast<f32>(rtW) / static_cast<f32>(rtH);
	//	Viewport fit = computeViewportKeepAspect(vp.x, vp.y, vp.w, vp.h, aspect);
	//	renderer->render->blitToDefaultFramebuffer(rt, fit.x, fit.y, fit.w, fit.h);
	//}

	//// Core::blitToRenderTarget（将 src 按 aspect 适配后 blit 到 dst 的 dstVp 区域）
	//void Core::blitToRenderTarget(RendererInfo::Ptr renderer, RenderTargetInfo::Ptr src, RenderTargetInfo::Ptr dst, const Viewport& dstVp) {
	//	if (!renderer || !renderer->render || !src || !dst) return;
	//	auto srcRt = src->getRenderTarget();
	//	auto dstRt = dst->getRenderTarget();
	//	if (!srcRt || !dstRt) return;
	//	u32 srcW = src->getWidth(), srcH = src->getHeight();
	//	if (srcW == 0 || srcH == 0) return;
	//	// 与 dstVp 像素尺寸一致时直通 blit，避免浮点 keep-aspect 舍入在合成 FBO 上留下 1px 级黑边（常被看成顶边条带）
	//	if (static_cast<int>(srcW) == dstVp.w && static_cast<int>(srcH) == dstVp.h) {
	//		renderer->render->blitToRenderTarget(srcRt, dstRt, dstVp.x, dstVp.y, dstVp.w, dstVp.h);
	//		return;
	//	}
	//	f32 aspect = static_cast<f32>(srcW) / static_cast<f32>(srcH);
	//	Viewport fit = computeViewportKeepAspect(dstVp.x, dstVp.y, dstVp.w, dstVp.h, aspect);
	//	renderer->render->blitToRenderTarget(srcRt, dstRt, fit.x, fit.y, fit.w, fit.h);
	//}

	//// Core::compositeToScreenViaComposite：先 blit 到合成 FBO，再等比贴屏
	//void Core::compositeToScreenViaComposite(RendererInfo::Ptr renderer, RenderTargetInfo::Ptr compositeRt,
	//	u32 designW, u32 designH, u32 windowW, u32 windowH,
	//	const std::vector<VirtualSceneInfo::Ptr>& ordered,
	//	std::function<bool(const VirtualSceneInfo::Ptr&)> isMainView)
	//{
	//	if (!renderer || !renderer->render || !compositeRt) return;
	//	auto dstRt = compositeRt->getRenderTarget();
	//	if (!dstRt) return;

	//	// 1. blit 各 vs 到合成 FBO（有用户创建的视图时跳过空白 mMain，只保留一个相机画面）
	//	bool hasUserView = false;
	//	for (const auto& v : ordered)
	//		if (v->order > 0 && v->viewport && v->renderTarget) { hasUserView = true; break; }
	//	renderer->render->setRenderTarget(dstRt);
	//	renderer->render->setClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	//	renderer->render->clear(true, true, false);
	//	for (const auto& vs : ordered) {
	//		if (!vs->viewport || !vs->renderTarget) continue;
	//		if (vs->order == 0 && !isMainView(vs)) continue;
	//		if (hasUserView && isMainView(vs)) continue;  // 跳过空白主视图
	//		blitToRenderTarget(renderer, vs->renderTarget, compositeRt, *vs->viewport);
	//	}

	//	// 2. 居中裁剪：从合成 FBO 取与窗口同比例、尽可能大的中心区域，blit 铺满窗口（超出部分裁掉，无拉伸无黑边）
	//	renderer->render->setRenderTarget(nullptr);
	//	renderer->render->setClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	//	renderer->render->clear(true, true, false);
	//	f32 cropAspect = (windowH > 0) ? static_cast<f32>(windowW) / static_cast<f32>(windowH) : 1.0f;
	//	int cropW, cropH, srcX, srcY;
	//	if (designH > 0 && designW / cropAspect <= static_cast<f32>(designH)) {
	//		cropW = static_cast<int>(designW);
	//		cropH = static_cast<int>(designW / cropAspect);
	//	} else {
	//		cropH = static_cast<int>(designH);
	//		cropW = static_cast<int>(designH * cropAspect);
	//	}
	//	cropW = (std::min)(cropW, static_cast<int>(designW));
	//	cropH = (std::min)(cropH, static_cast<int>(designH));
	//	srcX = (static_cast<int>(designW) - cropW) / 2;
	//	srcY = (static_cast<int>(designH) - cropH) / 2;
	//	renderer->render->blitToDefaultFramebuffer(dstRt, srcX, srcY, cropW, cropH, 0, 0, static_cast<int>(windowW), static_cast<int>(windowH));
	//}

	// Core::compositeToScreen
	// order==0 且非主视图：隐藏，不 blit 到屏幕，仅保留 FBO 供采样
	//void Core::compositeToScreen(RendererInfo::Ptr renderer, const std::vector<VirtualSceneInfo::Ptr>& ordered,
	//	std::function<bool(const VirtualSceneInfo::Ptr&)> isMainView)
	//{
	//	if (!renderer || !renderer->render) return;
	//	renderer->render->setRenderTarget(nullptr);
	//	renderer->render->setClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	//	renderer->render->clear(true, true, false);
	//	bool hasUserView = false;
	//	for (const auto& v : ordered)
	//		if (v->order > 0 && v->viewport && v->renderTarget) { hasUserView = true; break; }
	//	for (const auto& vs : ordered) {
	//		if (!vs->viewport || !vs->renderTarget) continue;
	//		if (vs->order == 0 && !isMainView(vs)) continue;  // 隐藏：只保留 FBO，不写入屏幕
	//		if (hasUserView && isMainView(vs)) continue;  // 跳过空白主视图
	//		blitToScreen(renderer, vs->renderTarget, *vs->viewport);
	//	}
	//}

	// Core::RendererInfo
	Core::RendererInfo::Ptr Core::RendererInfo::create(u32 w, u32 h) {
		return std::make_shared<RendererInfo>(w, h);
	}

	Core::RendererInfo::RendererInfo(u32 w, u32 h) {
		ff::Renderer::Descriptor des;
		des.mHeight = h;
		des.mWidth = w;
		render = ff::Renderer::create(des);
	}

	void Core::RendererInfo::setMouseMoveCallback(std::function<void(double x, double y)> onMouseMove) {
		if (render != nullptr) {
			render->setMouseMoveCallBack([onMouseMove](double x, double y)->void { onMouseMove(x, y); });
		}
	}

	void Core::RendererInfo::setMouseActionCallback(std::function<void(gi::MouseAction)> onMouseAction) {
		if (render != nullptr) {
			render->setMouseActionCallback([onMouseAction](ff::MouseAction ffAction)->void {
				auto gameAction = gi::MouseActionToRender(ffAction);
				onMouseAction(gameAction);
			});
		}
	}

	void Core::RendererInfo::setKeyboardActionCallback(std::function<void(gi::GameKeyState)> onBoardAction) {
		if (render != nullptr) {
			render->setKeyboardActionCallBack([onBoardAction](KeyBoardState keyState)->void {
				auto gameKeyState = gi::ToGameKeyState(keyState);
				onBoardAction(gameKeyState);
			});
		}
	}

	u32 Core::RendererInfo::getWidth() const {
		return render ? static_cast<u32>(render->getWidth()) : 0u;
	}

	u32 Core::RendererInfo::getHeight() const {
		return render ? static_cast<u32>(render->getHight()) : 0u;
	}

	f32 Core::RendererInfo::getAspect() const {
		u32 h = getHeight();
		return h > 0 ? static_cast<f32>(getWidth()) / static_cast<f32>(h) : 1.0f;
	}

	// Core::CameraInfo
	Core::CameraInfo::Ptr Core::CameraInfo::create() {
		return std::make_shared<CameraInfo>();
	}

	Core::CameraInfo::CameraInfo() {
		camera = ff::Camera::create();
		glm::mat4 mat = glm::mat4(1.0f);
		camera->setProjectionMatrix(mat);
		camera->mIsPerpectiveCamera = true;
	}

	ff::Camera::Ptr Core::CameraInfo::getCamera() {
		return camera;
	}

	void Core::CameraInfo::lookAt(const gm::vec3& target, const gm::vec3& up) {
		if (!camera) return;
		camera->lookAt(glm::vec3(target[0], target[1], target[2]), glm::vec3(up[0], up[1], up[2]));
	}

	void Core::CameraInfo::setPosition(f32 x, f32 y, f32 z) {
		if (camera) camera->setPosition(x, y, z);
	}

	void Core::CameraInfo::setPosition(const gm::vec3& pos) {
		setPosition(pos[0], pos[1], pos[2]);
	}

	gm::vec3 Core::CameraInfo::getPosition() const {
		if (!camera) return gm::vec3{ 0.0f, 0.0f, 0.0f };
		auto p = camera->getPosition();
		return gm::vec3{ p.x, p.y, p.z };
	}

	gm::vec3 Core::CameraInfo::getForward() const {
		if (!camera) return gm::vec3{ 0.0f, 0.0f, -1.0f };
		auto d = camera->getWorldDirection();
		return gm::vec3{ d.x, d.y, d.z };
	}

	gm::vec3 Core::CameraInfo::getRight() const {
		if (!camera) return gm::vec3{ 1.0f, 0.0f, 0.0f };
		auto r = camera->getRight();
		return gm::vec3{ r.x, r.y, r.z };
	}

	void Core::CameraInfo::rotateWorld(f32 x, f32 y, f32 z) {
		if (!camera) return;
		if (x != 0) camera->rotateXWorld(x);
		if (y != 0) camera->rotateYWorld(y);
		if (z != 0) camera->rotateZWorld(z);
	}

	void Core::CameraInfo::rotateLocal(f32 x, f32 y, f32 z) {
		if (!camera) return;
		if (x != 0) camera->rotateX(x);
		if (y != 0) camera->rotateY(y);
		if (z != 0) camera->rotateZ(z);
	}

	void Core::CameraInfo::rotateYawPitch(f32 yawDeg, f32 pitchDeg) {
		if (!camera) return;
		if (yawDeg != 0) camera->rotateYWorld(yawDeg);
		if (pitchDeg != 0) camera->rotateX(pitchDeg);
	}

	void Core::CameraInfo::setProjectionPerspective(f32 fovDeg, f32 aspect, f32 near, f32 far) {
		if (!camera) return;
		glm::mat4 proj = glm::perspective(glm::radians(fovDeg), aspect, near, far);
		camera->setProjectionMatrix(proj);
		camera->mIsPerpectiveCamera = true;
		camera->mIsOrthographicCamera = false;
	}

	void Core::CameraInfo::setProjectionOrthographic(f32 left, f32 right, f32 bottom, f32 top, f32 near, f32 far) {
		if (!camera) return;
		glm::mat4 proj = glm::ortho(left, right, bottom, top, near, far);
		camera->setProjectionMatrix(proj);
		camera->mIsPerpectiveCamera = false;
		camera->mIsOrthographicCamera = true;
	}

	// Core::SceneInfo
	Core::SceneInfo::Ptr Core::SceneInfo::create() {
		return std::make_shared<SceneInfo>();
	}

	Core::SceneInfo::SceneInfo() {
		scene = ff::Scene::create();
	}

	void Core::SceneInfo::addChild(CameraInfo::Ptr camera) {
		if (scene && camera && camera->camera)
			scene->addChild(camera->camera);
	}

	bool Core::SceneInfo::setAmbientLight(const gm::vec3& color)
	{

		if(ambientLight == nullptr)
		{
			ambientLight = ff::AmbientLight::create();
			scene->addChild(ambientLight);
		}

		ambientLight->mColor = glm::vec3(color[0], color[1], color[2]);
		// AmbientLight 构造默认 mIntensity=0.1，DriverLights::setupLights 用 color*intensity 写入 ambientLightColor；
		// 此处传入的 color 按「最终环境光」理解，避免 0.3 实际只有 0.03 导致场景发灰发黑。
		ambientLight->mIntensity = 1.0f;
		return false;
	}

	// Core::GroupInfo
	void Core::GroupInfo::setPosition(f32 x, f32 y, f32 z) {
		if (group == nullptr)
			assert(((void)"mesh is nullptr in GroupInfo", false));
		group->setPosition(x, y, z);
	}

	void Core::GroupInfo::setRotate(f32 x, f32 y, f32 z) {
		if (group == nullptr)
			assert(((void)"mesh is nullptr in GroupInfo", false));
		// ECS：绕世界 X/Y/Z 的欧拉角（度）。原先连续 setRotateByAxisAngle 每次都会整段重写旋转，
		// 只剩最后一次调用生效（多轴如 (50,50,0) 会丢 X；单轴递增也会与「合成欧拉」直觉不符）。
		// 固定顺序：先绕 X、再绕 Y、再绕 Z —— 即 R = Rz * Ry * Rx。
		const glm::mat4 rx = glm::rotate(glm::mat4(1.0f), glm::radians(x), glm::vec3(1.0f, 0.0f, 0.0f));
		const glm::mat4 ry = glm::rotate(glm::mat4(1.0f), glm::radians(y), glm::vec3(0.0f, 1.0f, 0.0f));
		const glm::mat4 rz = glm::rotate(glm::mat4(1.0f), glm::radians(z), glm::vec3(0.0f, 0.0f, 1.0f));
		const glm::mat4 rotMat = rz * ry * rx;
		group->setQuaternion(glm::quat_cast(rotMat));
	}

	void Core::GroupInfo::setScale(f32 x, f32 y, f32 z) {
		if (group == nullptr)
			assert(((void)"mesh is nullptr in GroupInfo", false));
		group->setScale(x, y, z);
	}

	// Core::MousePickInfo
	Core::MousePickInfo::Ptr Core::MousePickInfo::create() {
		auto p = std::make_shared<MousePickInfo>();
		p->mMousePick = ff::MousePick::create();
		return p;
	}

	void Core::MousePickInfo::setID(GroupInfo& groupInfo, u32 id) {
		if (mMousePick && groupInfo.group) mMousePick->setID(groupInfo.group, id);
	}

	void Core::MousePickInfo::removeID(u32 pickId) {
		if (mMousePick) mMousePick->removeID(pickId);
	}

	u32 Core::MousePickInfo::renderPick(RendererInfo::Ptr renderer, SceneInfo::Ptr scene, CameraInfo::Ptr camera, f32 mouseX, f32 mouseY) {
		if (!mMousePick || !renderer || !scene || !camera) return 0;
		return mMousePick->renderMousePick(renderer->render, scene->scene, camera->getCamera(), mouseX, mouseY);
	}

	// Core::addDefaultOverlayAmbientLight
	void Core::addDefaultOverlayAmbientLight(SceneInfo::Ptr sceneInfo) {
		if (!sceneInfo || !sceneInfo->scene) return;
		auto ambient = ff::AmbientLight::create();
		ambient->mColor = glm::vec3(0.7f);
		ambient->mIntensity = 1.2f;
		sceneInfo->scene->addChild(ambient);
	}

	// Core::setSkybox
	bool Core::setSkybox(SceneInfo::Ptr scene, const std::vector<std::string>& paths) {
		if (!scene || !scene->scene) return false;
		if (paths.size() == 1) {
			auto tex = ff::TextureLoader::load(paths[0]);
			scene->scene->mBackground = tex;
			scene->scene->mNeedUpdateBackground = true;
			return true;
		}
		if (paths.size() == 6) {
			auto cubeTex = ff::CubeTextureLoader::load(paths);
			scene->scene->mBackground = cubeTex;
			scene->scene->mNeedUpdateBackground = true;
			return true;
		}
		return false;
	}

}
