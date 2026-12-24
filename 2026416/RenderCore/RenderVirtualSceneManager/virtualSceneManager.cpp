#include "virtualSceneManager.h"
#include <algorithm>

namespace RC {

	Core::VirtualSceneInfo::Ptr VirtualSceneManager::createMain(u32 screenW, u32 screenH) {
		if (mMain) return mMain;
		auto vs = std::make_shared<Core::VirtualSceneInfo>();
		vs->scene = Core::SceneInfo::create();
		vs->scene->name = "";  // 内部场景，不对外
		vs->camera = Core::CameraInfo::create();
		vs->renderTarget = Core::RenderTargetInfo::create(screenW, screenH);
		vs->textureInfo = vs->renderTarget->getTextureInfo();
		vs->viewport = Core::Viewport{ 0, 0, static_cast<int>(screenW), static_cast<int>(screenH) };
		vs->order = 0;
		f32 aspect = (screenH > 0) ? static_cast<f32>(screenW) / static_cast<f32>(screenH) : 1.0f;
		vs->camera->setProjectionPerspective(60.0f, aspect, 0.1f, 100.0f);
		mVirtualScenes.push_back(vs);
		mMain = vs;
		return vs;
	}

	Core::VirtualSceneInfo::Ptr VirtualSceneManager::create(const std::string& cameraName, const std::string& sceneName,
		std::optional<Core::Viewport> viewport, u32 fboW, u32 fboH, int order)
	{
		if (mByName.count(cameraName)) return mByName.at(cameraName);
		if (fboW == 0 || fboH == 0) return nullptr;

		auto vs = std::make_shared<Core::VirtualSceneInfo>();
		vs->scene = getOrCreateScene(sceneName);
		vs->camera = Core::CameraInfo::create();
		vs->camera->name = cameraName;
		vs->renderTarget = Core::RenderTargetInfo::create(fboW, fboH);
		vs->textureInfo = vs->renderTarget->getTextureInfo();
		vs->viewport = viewport;
		vs->order = order;
		f32 aspect = (fboH > 0) ? static_cast<f32>(fboW) / static_cast<f32>(fboH) : 1.0f;
		vs->camera->setProjectionPerspective(60.0f, aspect, 0.1f, 100.0f);
		mVirtualScenes.push_back(vs);
		mByName[cameraName] = vs;
		std::sort(mVirtualScenes.begin(), mVirtualScenes.end(),
			[](const Core::VirtualSceneInfo::Ptr& a, const Core::VirtualSceneInfo::Ptr& b) { return a->order < b->order; });
		return vs;
	}

	Core::TextureInfo::Ptr VirtualSceneManager::getTextureInfo(const std::string& cameraName) const {
		auto vs = find(cameraName);
		return vs && vs->textureInfo ? vs->textureInfo : nullptr;
	}

	std::vector<Core::VirtualSceneInfo::Ptr> VirtualSceneManager::getRenderOrder() const {
		auto out = mVirtualScenes;
		std::sort(out.begin(), out.end(),
			[](const Core::VirtualSceneInfo::Ptr& a, const Core::VirtualSceneInfo::Ptr& b) { return a->order < b->order; });
		return out;
	}

	void VirtualSceneManager::destroy(const std::string& cameraName) {
		auto it = mByName.find(cameraName);
		if (it == mByName.end()) return;
		auto vs = it->second;
		bool isMain = (vs == mMain);
		auto sceneName = vs->scene->name;
		mByName.erase(it);
		mVirtualScenes.erase(std::remove(mVirtualScenes.begin(), mVirtualScenes.end(), vs), mVirtualScenes.end());
		if (isMain) mMain = nullptr;
		// vs 释放后 camera 和 scene 引用减少；主视图不回收，其他场景若无相机则移除
		if (!isMain && !sceneName.empty() && countCamerasUsingScene(sceneName) == 0)
			mScenesByName.erase(sceneName);
	}

	Core::VirtualSceneInfo::Ptr VirtualSceneManager::find(const std::string& cameraName) const {
		auto it = mByName.find(cameraName);
		return it != mByName.end() ? it->second : nullptr;
	}

	Core::SceneInfo::Ptr VirtualSceneManager::getOrCreateScene(const std::string& sceneName) {
		auto it = mScenesByName.find(sceneName);
		if (it != mScenesByName.end()) return it->second;
		auto scene = Core::SceneInfo::create();
		scene->name = sceneName;
		Core::addDefaultOverlayAmbientLight(scene);  // 命名场景也需要默认环境光
		mScenesByName[sceneName] = scene;
		return scene;
	}

	int VirtualSceneManager::countCamerasUsingScene(const std::string& sceneName) const {
		int n = 0;
		for (const auto& vs : mVirtualScenes)
			if (vs->scene && vs->scene->name == sceneName) ++n;
		return n;
	}

	bool VirtualSceneManager::setSkybox(const std::string& sceneName, const std::vector<std::string>& paths) {
		auto it = mScenesByName.find(sceneName);
		if (it == mScenesByName.end()) return false;
		return Core::setSkybox(it->second, paths);
	}

}
