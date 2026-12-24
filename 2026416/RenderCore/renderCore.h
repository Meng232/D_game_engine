#pragma once
#include "../../gameCore.h"
#include "RenderSceneManager/sceneManager.h"
#include "RenderInputManager/inputManager.h"
#include "RenderMeshOverlayManager/meshOverlayManager.h"
#include "RenderVirtualSceneManager/virtualSceneManager.h"
#include "core.h"
#include <memory>

/*
* 
* 目前为了时间效率,没有完全屏蔽掉渲染器的封装,未来更新计划 :
* 将Core中的渲染器结构写全,不直接调用
* 
*/

namespace RC {
	class RenderCore :private Core{
	public:
		//管理整个核心
		bool init(u32 width,u32 height);
		bool update();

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

	private:

		RenderCore();
		~RenderCore() = default;

	private:
		//渲染引擎管理器
		std::shared_ptr<SceneManager> mSceneManager{ nullptr };
		std::shared_ptr<InputManager> mInputManager{ nullptr };
		std::shared_ptr<MeshOverlayManager> mMeshOverlayManager{ nullptr };
		std::shared_ptr<VirtualSceneManager> mVirtualSceneManager{ nullptr };
		inline static RenderCore* instance{nullptr};
	};
}
