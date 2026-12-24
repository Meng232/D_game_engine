#pragma once
#include "renderCore.h"

namespace RC {

	RenderCore::RenderCore(){
	}

	bool RenderCore::init(u32 width,u32 height) {

		mRenderer = RendererInfo::create(width, height);
		mSceneManager = SceneManager::create();

		if (mInputManager == nullptr) {
		    mInputManager = InputManager::create();
		}
		mInputManager->init();

		getMeshOverlayManager()->init(width, height);

		auto vsMgr = getVirtualSceneManager();
		auto mainVs = vsMgr->createMain(width, height);
		mScene = mainVs->scene;
		mMainCamera = mainVs->camera;

		return true;
	}

	bool RenderCore::update() {
		mInputManager->processPickRequest();
		if (auto overlay = getMeshOverlayManager()) overlay->update(); //更新overlat相机投影矩阵
		if (mSceneManager) mSceneManager->update(); // 驱动骨骼动画

		auto vsMgr = getVirtualSceneManager();
		auto ordered = vsMgr->getRenderOrder();

		// 1. 渲染各 VirtualScene 到各自 FBO
		for (auto& vs : ordered) {
			if (!vs->scene || !vs->camera || !vs->renderTarget) continue;
			// createMain 的视图用 mMainCamera，其余用各自 vs->camera
			bool useMain = vsMgr->isMainView(vs) && mMainCamera;
			ff::Camera::Ptr cam = useMain ? mMainCamera->camera : vs->camera->camera;
			if (!cam) continue;
			mRenderer->render->enableShadow(true);  // 所有分块都开阴影
			mRenderer->render->setRenderTarget(vs->renderTarget->getRenderTarget());
			if (!mRenderer->render->render(vs->scene->scene, cam)) {
				mRenderer->render->setRenderTarget(nullptr);
				return false;
			}
		}

		mRenderer->render->enableShadow(true);

		// 2. 贴屏合成：绑定默认 framebuffer，清屏，blit 各 FBO 到其 viewport（order==0 且非主视图的不 blit）
		Core::compositeToScreen(mRenderer, ordered, [vsMgr](const auto& vs) { return vsMgr->isMainView(vs); });

		// 3. 渲染 overlay 层
		auto overlay = getMeshOverlayManager();
		if (overlay) overlay->renderAll(mRenderer->render);

		mRenderer->render->swap();
		return true;
	}
}

