#include "virtualSceneManager.h"

namespace RC {
	VirtualSceneManager::VirtualSceneManager()
	{

		//初始化

		auto w = mRenderer->getWidth();
		auto h = mRenderer->getHeight();

		mVirtualRenderTarget = Core::RenderTargetInfo::create( w, h ); //默认分辨率,后续可以改成动态的
	}
	//Core::VirtualSceneInfo::Ptr VirtualSceneManager::createMain(u32 screenW, u32 screenH) {

	//	/*
	//	* 默认缓冲主相机,主要用于鼠标点选
	//	*/

	//	return VirtualSceneInfo::Ptr();
	//}

	Core::VirtualSceneInfo::Ptr VirtualSceneManager::create(const std::string& cameraName, const std::string& sceneName,
		std::optional<Core::Viewport> viewport, u32 fboW, u32 fboH, u32 sampler)
	{

		if (auto iter = mVirtualRenderMap.find(sceneName);
			iter != mVirtualRenderMap.end()) {

			//存在过场景,相机不确定确定

			if (auto iterCamera = iter->second.find(cameraName);
					iterCamera != iter->second.end()) {
					//存在过相机,直接返回
					return iterCamera->second;
			}
			else {
				//从未存在过相机,创建一个新的相机
				auto vs = std::make_shared<Core::VirtualSceneInfo>();

				/*
				* 注意如果第一个相机没有场景会报错,但是不应该会发生这种情况
				*/
				vs->scene = iter->second.begin()->second->scene; //复用已有场景 //第一个相机的场景

				vs->camera = Core::CameraInfo::create();
				vs->camera->name = cameraName;
				vs->renderTarget = Core::RenderTargetInfo::create(fboW, fboH, sampler);
				vs->textureInfo = vs->renderTarget->getTextureInfo();
				vs->viewport = viewport;
				f32 aspect = (fboH > 0) ? static_cast<f32>(fboW) / static_cast<f32>(fboH) : 1.0f;
				vs->camera->setProjectionPerspective(80.0f, aspect, 0.1f, 100.0f);

				iter->second[cameraName] = vs;

				mVirtualRenderPool.push_back(vs);
				return vs;
			}

		}
		else {
			// 新 scene：iter 在 else 分支上为 end()，必须插入新桶，禁止对 iter->second 解引用
			auto vs = std::make_shared<Core::VirtualSceneInfo>();
			vs->scene = Core::SceneInfo::create();
			vs->camera = Core::CameraInfo::create();
			vs->camera->name = cameraName;
			vs->renderTarget = Core::RenderTargetInfo::create(fboW, fboH, sampler);
			vs->textureInfo = vs->renderTarget->getTextureInfo();
			vs->viewport = viewport;
			f32 aspect = (fboH > 0) ? static_cast<f32>(fboW) / static_cast<f32>(fboH) : 1.0f;
			vs->camera->setProjectionPerspective(80.0f, aspect, 0.1f, 100.0f);

			mVirtualRenderMap[sceneName][cameraName] = vs;
			mVirtualRenderPool.push_back(vs);
			return vs;
		}

		assert(((void)"error in VirtualSceneManager::create", false));
		return nullptr;
	}

	Core::TextureInfo::Ptr VirtualSceneManager::getTextureInfo(const std::string& cameraName) const {

		for (const auto& [_noUse, cameraMap] : mVirtualRenderMap) {
			for (const auto& [camKey, vs] : cameraMap) {
				if (camKey == cameraName)
					return vs->textureInfo;
			}
		}

		assert(((void)"error in VirtualSceneManager::getTextureInfo", false));

		return nullptr;
	}

	std::vector<Core::VirtualSceneInfo::Ptr> VirtualSceneManager::getVirtuals() const {
		return mVirtualRenderPool;
	}

	void VirtualSceneManager::destroy(const std::string& cameraName) {

		//从场景中删除相机,无相机删除场景
		for (auto& [sceneName, cameraMap] : mVirtualRenderMap) {
			for (auto& [camKey, vs] : cameraMap) {
				if (camKey == cameraName) {
					cameraMap.erase(camKey);
					mVirtualRenderPool.erase(std::remove(mVirtualRenderPool.begin(), mVirtualRenderPool.end(), vs), mVirtualRenderPool.end());
					if (cameraMap.empty()) {
						mVirtualRenderMap.erase(sceneName);
					}
					return;
				}
			}
		}

	}


	bool VirtualSceneManager::update() {
		//处理virtual全部逻辑


		auto& virtuals = this -> getVirtuals();

		for (auto& vs : virtuals) {
			if (!vs->scene || !vs->camera || !vs->renderTarget) continue;
			//main不参与渲染
			//bool useMain = vsMgr->isMainView(vs) && mMainCamera;
			//ff::Camera::Ptr cam = useMain ? mMainCamera->camera : vs->camera->camera;
			//if (!cam) continue;
			ff::Camera::Ptr cam = vs->camera->getCamera(); //这里camera缺少封装
			mRenderer->render->setRenderTarget(vs->renderTarget->getRenderTarget());

			if (!mRenderer->render->render(vs->scene->scene, cam)) {
				mRenderer->render->setRenderTarget(nullptr);
				return false;
			}
			
			int bx = 0, by = 0, bw = static_cast<int>(vs->renderTarget->getWidth()), bh = static_cast<int>(vs->renderTarget->getHeight());
			if (vs->viewport.has_value()) {
				bx = vs->viewport->x;
				by = vs->viewport->y;
				bw = vs->viewport->w;
				bh = vs->viewport->h;
			}
			mRenderer->render->blitFramebuffer(vs->renderTarget->getRenderTarget(), mVirtualRenderTarget->getRenderTarget(), bx, by, bw, bh, true);
		}

		mRenderer->render->setRenderTarget(nullptr);
		return true;
	}

	Core::CameraInfo::Ptr RC::VirtualSceneManager::getCamera(const std::string& cameraName) const
	{

		for (auto& [sceneN, camMap] : mVirtualRenderMap)
			for (auto& [camN, vsInfo] : camMap)
				if (camN == cameraName) return vsInfo->camera;

		assert((("VirtualSceneManager::getCamera not implemented", false)));
		return CameraInfo::Ptr();
	}

	bool RC::VirtualSceneManager::setSkybox(const std::string& sceneName, const std::vector<std::string>& paths)
	{
		const auto it = mVirtualRenderMap.find(sceneName);
		if (it == mVirtualRenderMap.end() || it->second.empty()) {
			assert((("VirtualSceneManager::setSkybox error scene not exist", false)));
			return false;
		}
		const Core::SceneInfo::Ptr scene = it->second.begin()->second->scene;
		if (scene == nullptr) {
			assert((("VirtualSceneManager::setSkybox error scene null", false)));
			return false;
		}
		return Core::setSkybox(scene, paths);
	}

	void VirtualSceneManager::resizeAggregateTarget(u32 width, u32 height) {
		if (width == 0u || height == 0u || !mVirtualRenderTarget) return;
		mVirtualRenderTarget->setSize(width, height);
	}

	Core::SceneInfo::Ptr VirtualSceneManager::getScene(const std::string& sceneName) const
	{


		const auto it = mVirtualRenderMap.find(sceneName);
		if (it != mVirtualRenderMap.end() && !it->second.empty()) {
			return it->second.begin()->second->scene; // 返回该场景下任意一个相机的场景信息
		}
		assert((("VirtualSceneManager::getScene error scene not exist", false)));
		return nullptr;
	}


	bool VirtualSceneManager::setAmbientLight(const std::string& sceneName, const gm::vec3& color)
	{
		//环境光

		auto scene = getScene(sceneName);
		if (scene) {
			scene->setAmbientLight(color);
			return true;
		}

		return false;
	}
}
