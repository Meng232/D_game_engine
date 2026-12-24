#pragma once
#include "../../../gameCore.h"
#include "../core.h"
#include <vector>
#include <unordered_map>

namespace RC {

	class VirtualSceneManager : private Core {
	public:
		using Ptr = std::shared_ptr<VirtualSceneManager>;

		VirtualSceneManager() = default;
		~VirtualSceneManager() = default;

		static Ptr create() {
			return std::make_shared<VirtualSceneManager>();
		}

		// 创建初始视图（全屏），用于维持程序、后期可加默认贴图；用 ECS 的 mMainCamera 渲染
		Core::VirtualSceneInfo::Ptr createMain(u32 screenW, u32 screenH);

		// 创建虚拟相机。cameraName 相机名，sceneName 场景名（任意名可共享）
		// order==0：隐藏，不 blit 到屏幕，仅保留 FBO 供 getTextureInfo 采样；order>0：按 order 排序 blit
		Core::VirtualSceneInfo::Ptr create(const std::string& cameraName, const std::string& sceneName,
			std::optional<Core::Viewport> viewport, u32 fboW, u32 fboH, int order = 0);

		// 按相机名获取 FBO 纹理，供用户采样
		Core::TextureInfo::Ptr getTextureInfo(const std::string& cameraName) const;

		std::vector<Core::VirtualSceneInfo::Ptr> getRenderOrder() const;

		void destroy(const std::string& cameraName);

		Core::VirtualSceneInfo::Ptr find(const std::string& cameraName) const;

		bool isMainView(const Core::VirtualSceneInfo::Ptr& vs) const { return vs == mMain; }

		// 设置场景天空盒。paths.size()==1 球面，paths.size()==6 立方体贴图
		bool setSkybox(const std::string& sceneName, const std::vector<std::string>& paths);

		// 按名字获取或创建场景，供 RenderObject 等使用
		Core::SceneInfo::Ptr getOrCreateScene(const std::string& sceneName);

	private:
		int countCamerasUsingScene(const std::string& sceneName) const;

		std::vector<Core::VirtualSceneInfo::Ptr> mVirtualScenes;
		std::unordered_map<std::string, Core::VirtualSceneInfo::Ptr> mByName;
		std::unordered_map<std::string, Core::SceneInfo::Ptr> mScenesByName;
		Core::VirtualSceneInfo::Ptr mMain{ nullptr };
	};

}
