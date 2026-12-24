#include "meshOverlayManager.h"
#include <glm/gtc/matrix_transform.hpp>

namespace RC {

	static void setupLayerCamera(Core::CameraInfo::Ptr camera, u32 width, u32 height) 
	{
		/*
		* 这里应该加一个needUpdate
		*/

		if (!camera || !camera->camera) return;
		f32 aspect = (height > 0) ? static_cast<f32>(width) / static_cast<f32>(height) : 1.0f;
		glm::mat4 proj = glm::perspective(glm::radians(60.0f), aspect, 0.1f, 100.0f);

		camera->camera->setProjectionMatrix(proj);
		camera->camera->mIsPerpectiveCamera = true;
		camera->camera->setPosition(glm::vec3(0.0f, 0.0f, 5.0f));

	}

	bool MeshOverlayManager::init(u32 width, u32 height) {
		mWidth = width;
		mHeight = height;
		return true;
	}

	MeshOverlayManager::LayerId MeshOverlayManager::createLayerWithId(LayerId id) {
		if (getLayer(id)) return id;
		OverlayLayer layer;
		layer.layerId = id;
		layer.scene = Core::SceneInfo::create();
		layer.camera = Core::CameraInfo::create();
		setupLayerCamera(layer.camera, mWidth, mHeight);
		Core::addDefaultOverlayAmbientLight(layer.scene);
		// camera as child of scene: cancel M in MVP for screen-space overlay (inventory, etc.)
		layer.scene->addChild(layer.camera);
		mLayers.push_back(std::move(layer));
		return id;
	}

	void MeshOverlayManager::destroyLayer(LayerId id) {
		auto it = std::find_if(mLayers.begin(), mLayers.end(),
			[id](const OverlayLayer& l) { return l.layerId == id; });
		if (it != mLayers.end()) {
			mActiveSet.erase(id);
			mActiveOrder.erase(std::remove(mActiveOrder.begin(), mActiveOrder.end(), id), mActiveOrder.end());
			mLayers.erase(it);
		}
	}

	void MeshOverlayManager::activate(LayerId id) {
		if (!getLayer(id)) return;
		if (mActiveSet.count(id)) return;
		mActiveSet.insert(id);
		mActiveOrder.push_back(id);
	}

	void MeshOverlayManager::deactivate(LayerId id) {
		mActiveSet.erase(id);
		mActiveOrder.erase(std::remove(mActiveOrder.begin(), mActiveOrder.end(), id), mActiveOrder.end());
	}

	OverlayLayer* MeshOverlayManager::getLayer(LayerId id) {
		auto it = std::find_if(mLayers.begin(), mLayers.end(),
			[id](const OverlayLayer& l) { return l.layerId == id; });
		return it != mLayers.end() ? &(*it) : nullptr;
	}

	void MeshOverlayManager::update() {
		if (!mRenderer || !mRenderer->render) return;
		u32 w = mRenderer->getWidth();
		u32 h = mRenderer->getHeight();
		f32 aspect = mRenderer->getAspect();
		if (w != mWidth || h != mHeight || aspect != mAspect) {
			mWidth = w;
			mHeight = h;
			mAspect = aspect;
			for (auto& layer : mLayers) {
				if (layer.scene && layer.camera)
					setupLayerCamera(layer.camera, mWidth, mHeight);
			}
		}
	}

	void MeshOverlayManager::renderAll(ff::Renderer::Ptr renderer) {
		if (!renderer) return;
		for (LayerId id : mActiveOrder) {
			OverlayLayer* layer = getLayer(id);
			if (layer && layer->scene && layer->scene->scene && layer->camera && layer->camera->camera)
				renderer->renderOverlay(layer->scene->scene, layer->camera->camera);
		}
	}

	std::vector<MeshOverlayManager::PickLayer> MeshOverlayManager::getPickLayersTopFirst() const {
		std::vector<PickLayer> out;
		out.reserve(mActiveOrder.size());
		for (auto it = mActiveOrder.rbegin(); it != mActiveOrder.rend(); ++it) {
			auto lit = std::find_if(mLayers.begin(), mLayers.end(),
				[id = *it](const OverlayLayer& l) { return l.layerId == id; });
			if (lit != mLayers.end() && lit->scene && lit->scene->scene && lit->camera && lit->camera->camera)
				out.emplace_back(lit->scene, lit->camera);
		}
		return out;
	}

} // namespace RC
