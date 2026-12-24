#pragma once
#include "gameCore.h"
#include "dataConvert.h"
#include "../../../ff/render/mousePick/mousePick.hpp"
#include "../../../ff/lights/ambientLight.h"
#include "../../../ff/render/renderTarget.h"
#include "../../../ff/textures/texture.h"
#include <vector>
#include <functional>

namespace RC {

	class Core {
	public:

		struct CameraInfo {
			using Ptr = std::shared_ptr<CameraInfo>;
			static Ptr create();
			CameraInfo();
			ff::Camera::Ptr getCamera();
			ff::Camera::Ptr camera;
			std::string name;

			void lookAt(const gm::vec3& target, const gm::vec3& up = gm::vec3{ 0.0f, 1.0f, 0.0f });
			void setPosition(f32 x, f32 y, f32 z);
			void setPosition(const gm::vec3& pos);
			gm::vec3 getPosition() const;
			/// 相机朝向（世界空间，已归一化）
			gm::vec3 getForward() const;
			/// 相机右侧（世界空间，已归一化）
			gm::vec3 getRight() const;
			/// 绕世界 X/Y/Z 轴叠加旋转，角度(度)
			void rotateWorld(f32 x, f32 y, f32 z);
			/// 绕自身 X/Y/Z 轴叠加旋转，角度(度)
			void rotateLocal(f32 x, f32 y, f32 z);
			/// 仅偏航+俯仰，不改变 up 向量（无滚转）。yawDeg 世界 Y 轴，pitchDeg 本地 X 轴，单位度
			void rotateYawPitch(f32 yawDeg, f32 pitchDeg);
			// 透视投影：fovDeg 垂直视场角(度)，aspect=宽/高，near/far 裁剪面
			void setProjectionPerspective(f32 fovDeg, f32 aspect, f32 near, f32 far);
			// 正交投影：left/right/bottom/top 视体范围，near/far 裁剪面
			void setProjectionOrthographic(f32 left, f32 right, f32 bottom, f32 top, f32 near, f32 far);
		};

		struct SceneInfo {
			using Ptr = std::shared_ptr<SceneInfo>;
			static Ptr create();
			SceneInfo();
			void addChild(CameraInfo::Ptr camera);
			ff::Scene::Ptr scene{ nullptr };
			std::string name;

			bool setAmbientLight(const gm::vec3& color);
			ff::AmbientLight::Ptr ambientLight{ nullptr };

		};

		// 贴屏区域（屏幕坐标）
		struct Viewport {
			int x{ 0 }, y{ 0 }, w{ 0 }, h{ 0 };
		};

		// 封装 ff::Texture，供上层采样；getTexture() 返回底层纹理
		struct TextureInfo {
			using Ptr = std::shared_ptr<TextureInfo>;
			TextureInfo() = default;
			u32 getWidth() const;
			u32 getHeight() const;
			ff::Texture::Ptr getTexture() const { return mTexture; }
			ff::Texture::Ptr mTexture{ nullptr };
		};

		// 封装 ff::RenderTarget，避免上层直接依赖 ff 实现
		struct RenderTargetInfo {

			using Ptr = std::shared_ptr<RenderTargetInfo>;
			RenderTargetInfo() = default;
			static Ptr create(u32 width, u32 height , u32 sampler = 0);
			u32 getWidth() const;
			u32 getHeight() const;
			void setSize(u32 width, u32 height);
			TextureInfo::Ptr getTextureInfo() const;
			ff::RenderTarget::Ptr getRenderTarget() const { return mRenderTarget; }
		private:
			ff::RenderTarget::Ptr mRenderTarget{ nullptr };
		};

		struct RendererInfo {
			using Ptr = std::shared_ptr<RendererInfo>;
			static Ptr create(u32 w, u32 h);
			RendererInfo(u32 w, u32 h);
			ff::Renderer::Ptr render{ nullptr };

			void setMouseMoveCallback(std::function<void(double x, double y)> onMouseMove);
			void setMouseActionCallback(std::function<void(gi::MouseAction)> onMouseAction);
			void setKeyboardActionCallback(std::function<void(gi::GameKeyState)> onBoardAction);

			u32 getWidth() const;
			u32 getHeight() const;
			f32 getAspect() const;
		};

		struct VirtualSceneInfo {
			using Ptr = std::shared_ptr<VirtualSceneInfo>;
			SceneInfo::Ptr scene{ nullptr };
			CameraInfo::Ptr camera{ nullptr };
			RenderTargetInfo::Ptr renderTarget{ nullptr };
			TextureInfo::Ptr textureInfo{ nullptr };  // 相机 FBO 的纹理，供用户采样
			std::optional<Viewport> viewport;
			int order{ 0 };
		};

		// 将 RenderTarget 内容 blit 到屏幕指定 viewport（保持 aspect）
		static void blitToScreen(RendererInfo::Ptr renderer, RenderTargetInfo::Ptr rtInfo, const Viewport& vp);
		/// 将 src 内容 blit 到 dst 的指定区域（用于合成 FBO，保持 src aspect）
		static void blitToRenderTarget(RendererInfo::Ptr renderer, RenderTargetInfo::Ptr src, RenderTargetInfo::Ptr dst, const Viewport& dstVp);
		/// 将各 vs FBO blit 到合成 FBO，再等比 blit 合成 FBO 到屏幕
		static void compositeToScreenViaComposite(
			RendererInfo::Ptr renderer, RenderTargetInfo::Ptr compositeRt,
			u32 designW, u32 designH, u32 windowW, u32 windowH,
			const std::vector<VirtualSceneInfo::Ptr>& ordered,
			std::function<bool(const VirtualSceneInfo::Ptr&)> isMainView
		);

		// 相机-场景对，创建即激活；camera->name 相机名，scene->name 场景名


		// 贴屏合成：绑定默认 framebuffer，清屏，按 order 将各 VirtualSceneInfo 的 FBO blit 到其 viewport
		// order==0 且非主视图：隐藏，不 blit，仅保留 FBO 供 getTextureInfo 采样
		static void compositeToScreen(RendererInfo::Ptr renderer, const std::vector<VirtualSceneInfo::Ptr>& ordered,
			std::function<bool(const VirtualSceneInfo::Ptr&)> isMainView);



		struct ModelInfo 
		{
			ff::Object3D::Ptr model;
			std::vector<ff::AnimationAction::Ptr> animatons;
		};

		struct GroupInfo {
			ff::Group::Ptr group{ nullptr };
			void setPosition(f32 x, f32 y, f32 z);
			void setRotate(f32 x, f32 y, f32 z);
			void setScale(f32 x, f32 y, f32 z);
		};

		struct MouseInfo {
			f64 PosX = 0;
			f64 PosY = 0;
			gi::MouseAction action;
		};

		struct MousePickInfo {
			using Ptr = std::shared_ptr<MousePickInfo>;
			static Ptr create();
			bool isValid() const { return mMousePick != nullptr; }
			void setID(GroupInfo& groupInfo, u32 id);
			void removeID(u32 pickId);
			u32 renderPick(RendererInfo::Ptr renderer, SceneInfo::Ptr scene, CameraInfo::Ptr camera, f32 mouseX, f32 mouseY);
		private:
			ff::MousePick::Ptr mMousePick{ nullptr };
		};

	public:
		inline static SceneInfo::Ptr mScene{ nullptr };
		inline static CameraInfo::Ptr mMainCamera{ nullptr };
		inline static RendererInfo::Ptr mRenderer{ nullptr }; 
		inline static std::unordered_map < u32, GroupInfo > mGroupPool;

	public:
		MouseInfo mMouseInfo;
		gi::GameKeyState mKeyBoardSetInfo;

		static void addDefaultOverlayAmbientLight(SceneInfo::Ptr sceneInfo);

		// 设置场景天空盒。paths.size()==1 球面，paths.size()==6 立方体贴图
		static bool setSkybox(SceneInfo::Ptr scene, const std::vector<std::string>& paths);
	};
}
