#include "meshOverlayManager.h"
#include <glm/glm.hpp>

namespace RC {



	static void setupLayerCamera(Core::CameraInfo::Ptr camera, u32 width, u32 height) {

		// Overlay camera: fixed position; adjust when improving 2D UI pipeline

		if (!camera || !camera->camera) return;

		f32 aspect = (height > 0) ? static_cast<f32>(width) / static_cast<f32>(height) : 1.0f;

		glm::mat4 proj = glm::perspective(glm::radians(80.0f), aspect, 0.1f, 100.0f);

		camera->camera->setProjectionMatrix(proj);

		camera->camera->mIsPerpectiveCamera = true;

		camera->camera->setPosition(glm::vec3(0.0f, 0.0f, 5.0f));

	}



	bool MeshOverlayManager::init(u32 width, u32 height) {

		mWidth = width;

		mHeight = height;

		mAspect = (height > 0) ? static_cast<f32>(width) / static_cast<f32>(height) : 1.0f;

		if (!mOverlayRenderTarget)

			mOverlayRenderTarget = Core::RenderTargetInfo::create(mWidth, mHeight);

		else

			mOverlayRenderTarget->setSize(mWidth, mHeight);

		for (auto& layer : mOverlayMap) {

			auto& cameraL = layer.second->camera;

				setupLayerCamera(cameraL, mWidth, mHeight);

			if (layer.second->renderTarget)

				layer.second->renderTarget->setSize(mWidth, mHeight);

		}

		return true;

	}



	void MeshOverlayManager::resizeTo(u32 width, u32 height) {

		if (width == 0u || height == 0u) return;

		mWidth = width;

		mHeight = height;

		mAspect = (height > 0u) ? static_cast<f32>(width) / static_cast<f32>(height) : 1.0f;

		if (!mOverlayRenderTarget)

			mOverlayRenderTarget = Core::RenderTargetInfo::create(mWidth, mHeight);

		else

			mOverlayRenderTarget->setSize(mWidth, mHeight);

		for (auto& layer : mOverlayMap) {

			if (layer.second && layer.second->renderTarget)

				layer.second->renderTarget->setSize(mWidth, mHeight);

			if (layer.second && layer.second->camera)

				setupLayerCamera(layer.second->camera, mWidth, mHeight);

		}

	}



	MeshOverlayManager::LayerId MeshOverlayManager::createOverlayInfo(LayerId id) {

		if (getLayer(id)) {

			assert(((void)"error in Overlay createOverlayInfo", false));

			return id;

	    }

		OverlayLayer layer;



		layer.scene = Core::SceneInfo::create();

		layer.camera = Core::CameraInfo::create();



		setupLayerCamera(layer.camera, mWidth, mHeight);

		Core::addDefaultOverlayAmbientLight(layer.scene);

		layer.scene->addChild(layer.camera);

        

		// Per-layer RT uses mWidth/mHeight; resize via init/resizeTo when window changes

		layer.renderTarget = Core::RenderTargetInfo::create(mWidth, mHeight);



		mOverlayMap[id] = std::make_shared<OverlayLayer>(std::move(layer));

		return id;

	}



	void MeshOverlayManager::destroyLayer(LayerId id) {



		const auto iter = mOverlayMap.find(id);

		if (iter == mOverlayMap.end()) return;



		mOverlaySta.erase(

			std::remove_if(mOverlaySta.begin(), mOverlaySta.end(),

				[&](const OverlayLayer::Ptr& a) {

					return iter->second->camera == a->camera && a->scene == iter->second->scene;

				}),

			mOverlaySta.end());



		mOverlayMap.erase(iter);

	}



	void MeshOverlayManager::activate(LayerId id) {

		if (!getLayer(id)) {

			assert(((void)"error activate overlay in  MeshOverlayManager::activate",false));

		    return; 

		}

		

		mOverlaySta.push_back(mOverlayMap[id]);

	}



	void MeshOverlayManager::deactivate(LayerId id) {



		// Remove from active stack

		auto iter = mOverlayMap.find(id);



		if (iter == mOverlayMap.end()) {

			assert(((void)"error deactivate overlay in  MeshOverlayManager::deactivate", false));

			return;

		}



		mOverlaySta.erase(

			std::remove_if(mOverlaySta.begin(), mOverlaySta.end(),

				[&](const OverlayLayer::Ptr& a) {

					return iter->second->camera == a->camera && a->scene == iter->second->scene;

				}),

			mOverlaySta.end());

	}



	OverlayLayer* MeshOverlayManager::getLayer(LayerId id) {

		const auto it = mOverlayMap.find(id);

		if (it != mOverlayMap.end())

			return it->second.get();

		return nullptr;

	}



	void MeshOverlayManager::update() {



		if (mOverlaySta.size() == 0) return;



		if (!mRenderer || !mRenderer->render) return;


		// Multi-layer: full-rect blit of each layer RT replaces untouched pixels with clear color (black),
		// so the foreground blit would hide the background. Composite on one target: clear only on first layer.
		auto renderer = mRenderer->render;

		const bool savedAutoClear = renderer->mAutoClear;
		const glm::vec4 savedClearColor = renderer->getClearColor();
		// 透明清屏：稀疏半透明 overlay（雨、UI 圆角）混在黑底上会变全黑；合成到主缓冲时再 alpha 混合
		renderer->setClearColor(0.0f, 0.0f, 0.0f, 0.0f);

		renderer->setRenderTarget(mOverlayRenderTarget->getRenderTarget());

		for (size_t i = 0; i < mOverlaySta.size(); ++i) {

			renderer->mAutoClear = (i == 0u);

			if (!renderer->render(mOverlaySta[i]->scene->scene, mOverlaySta[i]->camera->camera)) {

				renderer->mAutoClear = savedAutoClear;
				renderer->setClearColor(savedClearColor.x, savedClearColor.y, savedClearColor.z, savedClearColor.w);

				renderer->setRenderTarget(nullptr);

				return;

			}

		}

		renderer->mAutoClear = savedAutoClear;
		renderer->setClearColor(savedClearColor.x, savedClearColor.y, savedClearColor.z, savedClearColor.w);

		renderer->setRenderTarget(nullptr);



		// Per-layer RTs for picking

		for (size_t i = 0; i < mOverlaySta.size(); ++i) {

			renderer->setRenderTarget(mOverlaySta[i]->renderTarget->getRenderTarget());

			renderer->mAutoClear = true;

			renderer->render(mOverlaySta[i]->scene->scene, mOverlaySta[i]->camera->camera);

			renderer->setRenderTarget(nullptr);

		}

		renderer->mAutoClear = savedAutoClear;

	}



}


