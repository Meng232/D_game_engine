#pragma once
#include "gameCore.h"
#include "../../../RenderCore/renderCore.h"
#include "../../../RenderCore/core.h"
#include "../../../RenderCore/RenderVirtualSceneManager/virtualSceneManager.h"
/*
 * RC::VirtualView: 虚拟相机/视图操作接口
 * create(cameraName, sceneName, ...) 创建相机；destroy(cameraName) 删除相机；相机删光后自动回收场景
 */

namespace RC {

	namespace VirtualView {

		inline Core::VirtualSceneInfo::Ptr create(const std::string& cameraName, const std::string& sceneName,
			u32 fboW = 256, u32 fboH = 256, u32 sampler = 0,
			int vpX = 0, int vpY = 0, int vpW = 0, int vpH = 0)
		{
			auto rc = RenderCore::getInstance();
			auto mgr = rc ? rc->getVirtualSceneManager() : nullptr;
			if (!mgr) return nullptr;
			auto vp = (vpW > 0 && vpH > 0) ? std::optional<Core::Viewport>(Core::Viewport{ vpX, vpY, vpW, vpH }) : std::nullopt;
			return mgr->create(cameraName, sceneName, vp, fboW, fboH, sampler);
		}

		inline void destroy(const std::string& cameraName) {
			if (auto rc = RenderCore::getInstance())
				if (auto mgr = rc->getVirtualSceneManager())
					mgr->destroy(cameraName);
		}

		inline void lookAt(const std::string& cameraName, const gm::vec3& target, const gm::vec3& up = gm::vec3{ 0.0f, 1.0f, 0.0f }) {
			auto rc = RenderCore::getInstance();
			auto cam = rc && rc->getVirtualSceneManager() ? rc->getVirtualSceneManager()->getCamera(cameraName) : nullptr;
			if (cam) cam->lookAt(target, up);
		}

		inline void setPosition(const std::string& cameraName, f32 x, f32 y, f32 z) {
			auto rc = RenderCore::getInstance();
			auto cam = rc && rc->getVirtualSceneManager() ? rc->getVirtualSceneManager()->getCamera(cameraName) : nullptr;
			if (cam) cam->setPosition(x, y, z);
		}

		inline void setPosition(const std::string& cameraName, const gm::vec3& pos) {
			setPosition(cameraName, pos[0], pos[1], pos[2]);
		}

		inline gm::vec3 getPosition(const std::string& cameraName) {
			auto rc = RenderCore::getInstance();
			auto cam = rc && rc->getVirtualSceneManager() ? rc->getVirtualSceneManager()->getCamera(cameraName) : nullptr;
			return cam ? cam->getPosition() : gm::vec3{ 0.0f, 0.0f, 0.0f };
		}

		inline gm::vec3 getForward(const std::string& cameraName) {
			auto rc = RenderCore::getInstance();
			auto cam = rc && rc->getVirtualSceneManager() ? rc->getVirtualSceneManager()->getCamera(cameraName) : nullptr;
			return cam ? cam->getForward() : gm::vec3{ 0.0f, 0.0f, -1.0f };
		}

		inline gm::vec3 getRight(const std::string& cameraName) {
			auto rc = RenderCore::getInstance();
			auto cam = rc && rc->getVirtualSceneManager() ? rc->getVirtualSceneManager()->getCamera(cameraName) : nullptr;
			return cam ? cam->getRight() : gm::vec3{ 1.0f, 0.0f, 0.0f };
		}

		inline void rotateWorld(const std::string& cameraName, f32 x, f32 y, f32 z) {
			auto rc = RenderCore::getInstance();
			auto cam = rc && rc->getVirtualSceneManager() ? rc->getVirtualSceneManager()->getCamera(cameraName) : nullptr;
			if (cam) cam->rotateWorld(x, y, z);
		}

		inline void rotateLocal(const std::string& cameraName, f32 x, f32 y, f32 z) {
			auto rc = RenderCore::getInstance();
			auto cam = rc && rc->getVirtualSceneManager() ? rc->getVirtualSceneManager()->getCamera(cameraName) : nullptr;
			if (cam) cam->rotateLocal(x, y, z);
		}

		inline void rotateYawPitch(const std::string& cameraName, f32 yawDeg, f32 pitchDeg) {
			auto rc = RenderCore::getInstance();
			auto cam = rc && rc->getVirtualSceneManager() ? rc->getVirtualSceneManager()->getCamera(cameraName) : nullptr;
			if (cam) cam->rotateYawPitch(yawDeg, pitchDeg);
		}

		inline void rotateWorld(const std::string& cameraName, const gm::vec3& angles) { rotateWorld(cameraName, angles[0], angles[1], angles[2]); }
		inline void rotateLocal(const std::string& cameraName, const gm::vec3& angles) { rotateLocal(cameraName, angles[0], angles[1], angles[2]); }

		inline Core::TextureInfo::Ptr getTextureInfo(const std::string& cameraName) {
			auto rc = RenderCore::getInstance();
			auto mgr = rc ? rc->getVirtualSceneManager() : nullptr;
			return mgr ? mgr->getTextureInfo(cameraName) : nullptr;
		}



		// 设置场景天空盒。paths.size()==1 球面，paths.size()==6 立方体贴图
		inline bool setSkybox(const std::string& sceneName, const std::vector<std::string>& paths) {
			auto rc = RenderCore::getInstance();
			auto mgr = rc ? rc->getVirtualSceneManager() : nullptr;
			return mgr ? mgr->setSkybox(sceneName, paths) : false;
		}

		inline bool setAmbientLight(std::string name , gm::vec3 color){
			auto rc = RenderCore::getInstance();
			auto mgr = rc ? rc->getVirtualSceneManager() : nullptr;
			return mgr ? mgr->setAmbientLight(name, color) : false;
		}

	}

	class VirtualViewMixin {
	public:
		VirtualViewMixin() = default;
		~VirtualViewMixin() = default;

		struct Api {
			Core::VirtualSceneInfo::Ptr create(const std::string& cameraName, const std::string& sceneName,
				u32 fboW = 256, u32 fboH = 256, u32 sampler = 0,
				int vpX = 0, int vpY = 0, int vpW = 0, int vpH = 0) const
			{
				return VirtualView::create(cameraName, sceneName, fboW, fboH, sampler, vpX, vpY, vpW, vpH);
			}
			void destroy(const std::string& cameraName) const { VirtualView::destroy(cameraName); }
			void lookAt(const std::string& cameraName, const gm::vec3& target, const gm::vec3& up = gm::vec3{ 0.0f, 1.0f, 0.0f }) const { VirtualView::lookAt(cameraName, target, up); }
			void setPosition(const std::string& cameraName, f32 x, f32 y, f32 z) const { VirtualView::setPosition(cameraName, x, y, z); }
			void setPosition(const std::string& cameraName, const gm::vec3& pos) const { VirtualView::setPosition(cameraName, pos); }
			gm::vec3 getPosition(const std::string& cameraName) const { return VirtualView::getPosition(cameraName); }
			gm::vec3 getForward(const std::string& cameraName) const { return VirtualView::getForward(cameraName); }
			gm::vec3 getRight(const std::string& cameraName) const { return VirtualView::getRight(cameraName); }
			void rotateWorld(const std::string& cameraName, f32 x, f32 y, f32 z) const { VirtualView::rotateWorld(cameraName, x, y, z); }
			void rotateWorld(const std::string& cameraName, const gm::vec3& angles) const { VirtualView::rotateWorld(cameraName, angles); }
			void rotateLocal(const std::string& cameraName, f32 x, f32 y, f32 z) const { VirtualView::rotateLocal(cameraName, x, y, z); }
			void rotateLocal(const std::string& cameraName, const gm::vec3& angles) const { VirtualView::rotateLocal(cameraName, angles); }
			void rotateYawPitch(const std::string& cameraName, f32 yawDeg, f32 pitchDeg) const { VirtualView::rotateYawPitch(cameraName, yawDeg, pitchDeg); }
			Core::TextureInfo::Ptr getTextureInfo(const std::string& cameraName) const { return VirtualView::getTextureInfo(cameraName); }
			bool setSkybox(const std::string& sceneName, const std::vector<std::string>& paths) const { return VirtualView::setSkybox(sceneName, paths); }

			bool setAmbientLight(std::string sceneName, gm::vec3 color) { return VirtualView::setAmbientLight(sceneName, color); }
		};

		Api vv;
	};

}
