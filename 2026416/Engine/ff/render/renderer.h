#pragma once
#include "../global/base.h"
#include "../camera/camera.h"
#include "../core/object3D.h"
#include "../core/geometry.h"
#include "../objects/mesh.h"
#include "../objects/renderableObject.h"
#include "../scene/scene.h"
#include "renderTarget.h"
#include "driver/driverAttributes.h"
#include "driver/driverBindingState.h"
#include "driver/driverPrograms.h"
#include "driver/driverWindow.h"
#include "driver/driverRenderList.h"
#include "driver/driverTextures.h"
#include "driver/driverObjects.h"
#include "driver/driverInfo.h"
#include "driver/driverState.h"
#include "driver/driverMaterials.h"
#include "driver/driverBackground.h"
#include "driver/driverRenderState.h"
#include "driver/driverRenderTargets.h"
#include "driver/driverShadowMap.h"
#include "../math/frustum.h"

#include "../material/ShaderMaterial.h"

namespace ff {

	class Renderer:public std::enable_shared_from_this<Renderer> {
	public:
	 	friend class DriverShadowMap;
		friend class MousePick;

		struct Descriptor {
			uint32_t mWidth{ 800 };
			uint32_t mHeight{ 600 };
		};

		using OnSizeCallback = std::function<void(int width, int height)>;

		using Ptr = std::shared_ptr<Renderer>;
		static Ptr create(const Descriptor& descriptor) 
		{
			return std::make_shared <Renderer>(descriptor);
		}

		Renderer(const Descriptor& descriptor) noexcept;

		~Renderer() noexcept;

		bool render(Scene::Ptr scene, Camera::Ptr camera);

		void swap() noexcept;

		void setSize(int width, int height) noexcept;

		/// 每帧与 glfwGetFramebufferSize 对齐，避免 mWidth/mHeight 滞后导致贴屏 blit 未盖住整帧缓冲（常见为窗口顶部一条黑边）
		void syncFramebufferSizeFromWindow() noexcept;

		void setRenderTarget(const RenderTarget::Ptr& renderTarget) noexcept;

		void setFrameSizeCallBack(const OnSizeCallback& callback) noexcept;

		void setMouseMoveCallBack(const DriverWindow::MouseMoveCallback& callback) noexcept;

		void setMouseActionCallback(const DriverWindow::MouseActionCallback& callback) noexcept;

		void setKeyboardActionCallBack(const DriverWindow::KeyboardActionCallback& callback) noexcept;

		RenderTarget::Ptr getRenderTarget() const noexcept;

		void setClearColor(float r, float g, float b, float a) noexcept;

		glm::vec4 getClearColor() const noexcept;

		void enableShadow(bool enable) noexcept;

		void clear(bool color = true, bool depth = true, bool stencil = true) noexcept;

		float getHight() const noexcept { return mHeight; }

		float getWidth() const noexcept { return mWidth; }

		void setViewport(glm::vec4 view) { mState->viewport(view); }

		// 贴屏 blit 用：获取 RenderTarget 对应的 FBO ID
		unsigned int getFrameBufferId(const RenderTarget::Ptr& renderTarget) const noexcept;


		/// 源全幅 blit 到 (dstX,dstY)、dstW×dstH；dst 空为 0 号。copyDepth true 追加深度（NEAREST），false 仅颜色（LINEAR）；不含模板
		void blitFramebuffer(const RenderTarget::Ptr& src, const RenderTarget::Ptr& dst, int dstX, int dstY, int dstW, int dstH, bool copyDepth);

		/// 确保纹理已上传，返回 GL 纹理对象（用于自定义全屏 present 等 raw GL）
		unsigned int getTextureGpuHandle(const Texture::Ptr& texture) noexcept;

		/// 在当前已绑定的 framebuffer 上绘制 NDC 全屏四边形；顶点即裁剪坐标，不使用 model 矩阵。须先 setRenderTarget + viewport。
		void drawDirectScreenSpaceQuad(const Texture::Ptr& tex, float opacity) noexcept;

	public:

		bool mAutoClear{ true };

	private:

		void ensureScreenQuadResources() noexcept;

		void projectObject(const Object3D::Ptr& object, uint32_t groupOrder, bool sortObjects) noexcept;


		void renderScene(const DriverRenderList::Ptr& currentRenderList, const Scene::Ptr& scene, const Camera::Ptr& camera) noexcept;

		void renderObjects(
			const std::vector<RenderItem::Ptr>& renderItems, 
			const Scene::Ptr& scene, 
			const Camera::Ptr& camera) noexcept;

		void renderObject(
			const RenderableObject::Ptr& object,
			const Scene::Ptr& scene, 
			const Camera::Ptr& camera,
			const Geometry::Ptr& geometry,
			const Material::Ptr& material) noexcept;

		void renderBufferDirect(
			const RenderableObject::Ptr& object,
			const Scene::Ptr& scene,
			const Camera::Ptr& camera,
			const Geometry::Ptr& geometry,
			const Material::Ptr& material) noexcept;

		DriverProgram::Ptr setProgram(
			const Camera::Ptr& camera,
			const Scene::Ptr& scene, 
			const Geometry::Ptr& geometry,
			const Material::Ptr& material, 
			const RenderableObject::Ptr& object) noexcept;

		DriverProgram::Ptr Renderer::setProgram(
			const Camera::Ptr& camera,
			const Scene::Ptr& scene,
			const Geometry::Ptr& geometry,
			const ShaderMaterial::Ptr& material,
			const RenderableObject::Ptr& object
		) noexcept;

		DriverProgram::Ptr getProgram(
			const Material::Ptr& material,
			const Scene::Ptr& scene,
			const RenderableObject::Ptr& object) noexcept;

		void updateCommonMaterialProperties(
			const Material::Ptr& material, 
			const DriverProgram::Parameters::Ptr& parameters) noexcept;

		bool materialNeedsLights(const Material::Ptr& material) noexcept;

		void makeLightsNeedUpdate(UniformHandleMap& lightsUniformMap) noexcept;

	public:
		DriverMaterials::Ptr getDirverMaterials() noexcept { return mMaterials; }

	private:
		int mWidth{ 800 };
		int mHeight{ 600 };

		OnSizeCallback mOnSizeCallback{ nullptr };

		bool		mSortObject{ true };

		glm::mat4	mCurrentViewMatrix = glm::mat4(1.0f);

		glm::vec4	mViewport{};

		RenderTarget::Ptr	mCurrentRenderTarget{ nullptr };

		DriverWindow::Ptr		mWindow{ nullptr };
		DriverRenderList::Ptr	mRenderList{ nullptr };
		DriverTextures::Ptr		mTextures{ nullptr };
		DriverAttributes::Ptr   mAttributes{ nullptr };
		DriverInfo::Ptr			mInfos{ nullptr };
		DriverState::Ptr		mState{ nullptr };
		DriverObjects::Ptr		mObjects{ nullptr };
		DriverGeometries::Ptr	mGeometries{ nullptr };
		DriverPrograms::Ptr		mPrograms{ nullptr };
		DriverBindingStates::Ptr	mBindingStates{ nullptr };
		DriverMaterials::Ptr	mMaterials{ nullptr };
		DriverBackground::Ptr	mBackground{ nullptr };
		DriverRenderState::Ptr	mRenderState{ nullptr };
		DriverRenderTargets::Ptr mRenderTargets{ nullptr };
		DriverShadowMap::Ptr	mShadowMap{ nullptr };

		Frustum::Ptr			mFrustum{ nullptr };

		//dummy objects
		Scene::Ptr				mDummyScene = Scene::create();

		Geometry::Ptr			mScreenQuadGeometry{ nullptr };
		Mesh::Ptr				mScreenQuadMesh{ nullptr };
		Camera::Ptr				mScreenQuadCamera{ nullptr };
	};
}