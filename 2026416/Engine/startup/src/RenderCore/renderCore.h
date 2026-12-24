#pragma once
#include "gameCore.h"
// gameCore.h：FF_USE_TEST_MAP_LEVEL — 地图调试模式由 TwoLevel 切换 MapLevel / TestMapLoadLevel，此处仅复用同一宏可见性
#include "RenderSceneManager/sceneManager.h"
#include "RenderInputManager/inputManager.h"
#include "RenderMeshOverlayManager/meshOverlayManager.h"
#include "RenderVirtualSceneManager/virtualSceneManager.h"
#include "RenderRcOpengl/GlRender.h"
#include "core.h"
#include <memory>
#include <string>

// RenderCore orchestrates SceneManager, virtual views, overlay, compositing

namespace RC {

	class RenderCore :private Core{
	public:
		// init: window size; designW/H > 0 enables design-resolution composite FBO + letterboxed present
		bool init(u32 width, u32 height, u32 designW = 0, u32 designH = 0);
		bool update();

		// Drawable pixel size from Renderer (after Glfw sync)
		u32 getDrawableWidth() const;
		u32 getDrawableHeight() const;

		// Size for virtual-view / overlay rendering: design W/H when fixed canvas, else drawable
		u32 getRenderBufferWidth() const;
		u32 getRenderBufferHeight() const;

		static RenderCore* getInstance() {
			if (instance == nullptr) {
				instance = new RenderCore();
			}
			return instance;
		}
		
		SceneManager::Ptr getSceneManager(){
			if (mSceneManager == nullptr) {
				assert((("error mSceneManager no init in getSceneManager renderCore", false)));
            }
			return mSceneManager;
		}

		InputManager::Ptr getInputManager() {
			if (mInputManager == nullptr) {
				mInputManager = std::make_shared<InputManager>();
			}
			return mInputManager;
		}

		MeshOverlayManager::Ptr getMeshOverlayManager() {
			if (mMeshOverlayManager == nullptr) {
				mMeshOverlayManager = MeshOverlayManager::create();
			}
			return mMeshOverlayManager;
		}

		VirtualSceneManager::Ptr getVirtualSceneManager() {
			if (mVirtualSceneManager == nullptr) {
				mVirtualSceneManager = VirtualSceneManager::create();
			}
			return mVirtualSceneManager;
		}

		/// false：virtual→core 后再 blit overlay（主菜单）。true：overlay 先 alpha 叠到 aggregate virtual，再 virtual→core。
		void setOverlayCompositeAlphaBlend(bool enable) { mOverlayCompositeAlphaBlend = enable; }
		bool getOverlayCompositeAlphaBlend() const { return mOverlayCompositeAlphaBlend; }

		/// 每帧在 swap 前用 FF 直接画到默认 framebuffer（不走 MeshOverlay）。空路径关闭。
		void setDirectScreenOverlay(const std::string& imagePath, float opacity = 1.0f);
		void clearDirectScreenOverlay();

	private:

		RenderCore();
		~RenderCore() = default;

		// Keep virtual aggregate + overlay RTs in sync with window or fixed design size
		void syncDrawablesToFramebuffer(int w, int h);

		Core::RenderTargetInfo::Ptr mCompositeFbo{ nullptr };
		Core::RenderTargetInfo::Ptr mBlurScratchFbo{ nullptr };
		RcRender mRcRender{};
		// When mFixedDesignCanvas: composite and intermediates use mDesignW x mDesignH
		u32 mDesignW{ 0 };
		u32 mDesignH{ 0 };
		bool mFixedDesignCanvas{ false };
		bool mOverlayCompositeAlphaBlend{ false };

		std::string mDirectScreenOverlayPath;
		float mDirectScreenOverlayOpacity{ 1.0f };

	private:
		std::shared_ptr<SceneManager> mSceneManager{ nullptr };
		std::shared_ptr<InputManager> mInputManager{ nullptr };
		std::shared_ptr<MeshOverlayManager> mMeshOverlayManager{ nullptr };
		std::shared_ptr<VirtualSceneManager> mVirtualSceneManager{ nullptr };
		inline static RenderCore* instance{nullptr};
	};

	/// 全屏叠图（FF 直接画到默认 framebuffer，不经 MeshOverlay）。path 为空则关闭。
	inline void ff_set_direct_fullscreen_overlay(const char* pngPath, float opacity = 1.0f) {
		if (!pngPath || !pngPath[0])
			RenderCore::getInstance()->clearDirectScreenOverlay();
		else
			RenderCore::getInstance()->setDirectScreenOverlay(std::string(pngPath), opacity);
	}
}
