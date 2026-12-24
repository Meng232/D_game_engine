#pragma once
#include "gameCore.h"
#include "../core.h"

namespace RC {

	class VirtualSceneManager : private Core {
	public:
		using Ptr = std::shared_ptr<VirtualSceneManager>;

		VirtualSceneManager();

		~VirtualSceneManager() = default;

		static Ptr create() {
			return std::make_shared<VirtualSceneManager>();
		}

		Core::VirtualSceneInfo::Ptr create(const std::string& cameraName, const std::string& sceneName,
			std::optional<Core::Viewport> viewport, u32 fboW, u32 fboH, u32 sampler = 0);

		Core::TextureInfo::Ptr getTextureInfo(const std::string& cameraName) const;

		std::vector<Core::VirtualSceneInfo::Ptr> getVirtuals() const;

		void destroy(const std::string& cameraName);

		bool update(); //用于渲染全部virtualScene

		Core::RenderTargetInfo::Ptr getVirtualRenderTarget() const { return mVirtualRenderTarget; }

		Core::CameraInfo::Ptr getCamera(const std::string& cameraName) const;
		bool setSkybox(const std::string& sceneName, const std::vector<std::string>& paths);

		/// 聚合用离屏 RT（所有 virtual 画完再 blit 到这里），与合成/窗口策略对齐后由 RenderCore 调用
		void resizeAggregateTarget(u32 width, u32 height);

		Core::SceneInfo::Ptr getScene(const std::string& sceneName) const;


		bool setAmbientLight(const std::string& sceneName, const gm::vec3& color);
	private:

		std::vector<Core::VirtualSceneInfo::Ptr> mVirtualRenderPool; //遍历渲染
		//场景名字 -> 相机名字 -> 虚拟场景信息
		std::unordered_map<std::string, std::unordered_map<std::string , Core::VirtualSceneInfo::Ptr>> mVirtualRenderMap;
		Core::VirtualSceneInfo::Ptr mMain{ nullptr };

		Core::RenderTargetInfo::Ptr mVirtualRenderTarget{ nullptr }; //控制整个virtual的帧缓冲
	};

}
