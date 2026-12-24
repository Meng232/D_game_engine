#include "driverShadowMap.h"
#include "driverShadowMap.h"
#include "driverObjects.h"
#include "driverRenderState.h"
#include "driverState.h"
#include "../renderer.h"

namespace ff {

	DriverShadowMap::DriverShadowMap(Renderer* renderer, const std::shared_ptr<DriverObjects>& objects, const std::shared_ptr<DriverState>& state) noexcept {
		mRenderer = renderer;
		mObjects = objects;
		mState = state;
	}

	DriverShadowMap::~DriverShadowMap() noexcept {}

	//任务
	// 1 填充Uniforms（shadowMapUniform， shadowMatrixUniform）
	// 2 生成每个光源的RenderTarget
	// 3 为每个光源渲染自己的ShadowMap
	//
	void DriverShadowMap::render(const std::shared_ptr<DriverRenderState>& renderState, const Scene::Ptr& scene, const Camera::Ptr& camera) noexcept {
		if (!mEnabled) return;

		//store old state
		auto currentRenderTarget = mRenderer->getRenderTarget();
		auto currentClearColor = mRenderer->getClearColor();

		auto restoreViewportForCurrentTarget = [&]() {
			if (currentRenderTarget) {
				mState->viewport(glm::vec4(0.0f, 0.0f,
					static_cast<float>(currentRenderTarget->getWidth()),
					static_cast<float>(currentRenderTarget->getHeight())));
			} else {
				mState->viewport(glm::vec4(0.0f, 0.0f,
					mRenderer->getWidth(),
					mRenderer->getHight()));
			}
		};

		//将会产生阴影的光源数组取出
		auto& lights = renderState->mShadowsArray;

		//取出来光照系统的outMap
		auto& uniforms = renderState->mLights->mState.mLightUniformHandles;

		//clear shadow matrix array
		auto& shadowMapArray = uniforms["directionalShadowMap"];
		clearPureArrayUniform(std::any_cast<std::vector<Texture::Ptr>>(&shadowMapArray.mValue)); //已经在上一个步骤清理,可优化

		auto& shadowMatrixArray = uniforms["directionalShadowMatrix"];
		clearPureArrayUniform(std::any_cast<std::vector<glm::mat4>>(&shadowMatrixArray.mValue)); //已经在上一个步骤清理,可优化

		// 无阴影光源时：不得改 blend/depth/clear，也不得把 viewport 设成窗口尺寸（当前绑定常为设计分辨率离屏 RT），否则 overlay/virtual 清屏与绘制落在错误区域，整层不可见。
		if (lights.empty()) {
			restoreViewportForCurrentTarget();
			return;
		}

		mState->setBlending(BlendingType::NoBlending);
		mState->setDepth(true, true, CompareFunction::Less, 1.0f);

		mRenderer->setClearColor(1.0f, 1.0f, 1.0f, 1.0f);

		//render depth map 

		glm::vec2 shadowMapSize = glm::vec2(0.0f);
		glm::vec4 viewport = glm::vec4(0.0f);
		glm::vec2 viewportSize = glm::vec2(0.0f);
		glm::vec2 shadowFrameExtents = glm::vec2(1.0f);//为了兼容点光源，但是在这里没有用
		Frustum::Ptr frustum = nullptr;

		for (uint32_t i = 0; i < lights.size(); ++i) {
			auto light = lights[i];
			auto shadow = light->mShadow;

			if (shadow == nullptr) {
				std::cout << "Error: light has no shadow when rendering shadow map!" << std::endl;
				return;
			}

			shadowMapSize = shadow->mMapSize;
			shadowFrameExtents = shadow->mFrameExtent;//todo
			viewportSize = shadow->mMapSize;

			if (shadow->mRenderTarget == nullptr) {
				RenderTarget::Options options;
				options.mMinFilter = TextureFilter::NearestFilter;
				options.mMagFilter = TextureFilter::NearestFilter;
				options.mFormat = TextureFormat::RGBA;

				shadow->mRenderTarget = RenderTarget::create(shadowMapSize.x, shadowMapSize.y, options);
			}
			//give map to uniform handle
			//把颜色附件当中的纹理,加到了当前的pureArrayUniform中的vector中了
			pushPureArrayUniform(shadow->mRenderTarget->getTexture(), std::any_cast<std::vector<Texture::Ptr>>(&shadowMapArray.mValue));

			//开始向当前的shadowMap上面绘制，输出深度信息
			mRenderer->setRenderTarget(shadow->mRenderTarget);
			mRenderer->clear();

			//设置opengl渲染视口用的
			viewport = { 0.0f, 0.0f, viewportSize.x, viewportSize.y };

			mState->viewport(viewport);
			
			//初始化视锥体和一堆矩阵,自己的内部mMatrix其实就是 修正矩阵和pv合体!!!
			shadow->updateMatrices(light);

			//update uniform shadowmap matrix
			pushPureArrayUniform(shadow->mMatrix, std::any_cast<std::vector<glm::mat4>>(&shadowMatrixArray.mValue));

			frustum = shadow->getFrustum();

			renderObject(scene, camera, shadow->mCamera, light, frustum);
		}

		mRenderer->setRenderTarget(currentRenderTarget);
		mRenderer->setClearColor(currentClearColor.x, currentClearColor.y, currentClearColor.z, currentClearColor.w);

		restoreViewportForCurrentTarget();
	}

	void DriverShadowMap::renderObject(
		const Object3D::Ptr& object,
		const Camera::Ptr& camera,
		const Camera::Ptr& shadowCamera,
		const Light::Ptr& light,
		const Frustum::Ptr& frustum) noexcept
	{
		if (!object->mVisible) return;

		if (object->mIsRenderableObject) {
			auto renderableObject = std::static_pointer_cast<RenderableObject>(object);

			if (renderableObject->mCastShadow && frustum->intersectObject(renderableObject)) {
				renderableObject->updateModelViewMatrix(shadowCamera->getWorldMatrixInverse());

				auto geometry = mObjects->update(renderableObject);

				//所有物体统一使用默认的深度材质
				auto material = mDefaultDepthMaterial;

				mRenderer->renderBufferDirect(renderableObject, nullptr, shadowCamera, geometry, material);
			}
			else {
				//std::cout << std::endl;
				//
				//注意一下这里不是主渲染,不开阴影else就不处理
			}

		}

		auto children = object->getChildren();
		for (const auto& child : children) {
			renderObject(child, camera, shadowCamera, light, frustum);
		}
	}
	void ff::DriverShadowMap::isOpenShadowMap(bool _is) noexcept
	{
		mEnabled = _is;
	}
}