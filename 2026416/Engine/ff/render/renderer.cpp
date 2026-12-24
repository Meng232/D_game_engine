#include "renderer.h"
#include "../core/attribute.h"
#include "../material/meshScreenSpaceMaterial.h"
#include "../objects/group.h"
#include "../objects/skinnedMesh.h"
#include "../tools/timer.h"
#include "../log/debugLog.h"
#include <GLFW/glfw3.h>
#include <vector>

namespace ff {

	//全局静态函数，当窗体发生size变动的时候，会调用本函数
	static void onFrameSizeCallback(DriverWindow* dwindow, int width, int height) {
		if (dwindow->mRenderer != nullptr) {
			dwindow->mRenderer->setSize(width, height);
		}
	}

	Renderer::Renderer(const Descriptor& descriptor) noexcept {
		mWidth = descriptor.mWidth;
		mHeight = descriptor.mHeight;

		mViewport = { 0.0f, 0.0f, mWidth, mHeight };

		//我们的窗口回调函数写在render中
		mWindow = DriverWindow::create(this, mWidth, mHeight);
		mWindow->setFrameSizeCallBack(onFrameSizeCallback);

		mInfos = DriverInfo::create();
		mRenderList = DriverRenderList::create();
		mAttributes = DriverAttributes::create();
		mState = DriverState::create();
		mBindingStates = DriverBindingStates::create(mAttributes);
		mGeometries = DriverGeometries::create(mAttributes, mInfos, mBindingStates);
		mObjects = DriverObjects::create(mGeometries, mAttributes, mInfos);
		mPrograms = DriverPrograms::create();
		mMaterials = DriverMaterials::create(mPrograms);
		mBackground = DriverBackground::create(this, mObjects);
		mRenderState = DriverRenderState::create();
		mRenderTargets = DriverRenderTargets::create();
		mTextures = DriverTextures::create(mInfos, mRenderTargets);
		mShadowMap = DriverShadowMap::create(this, mObjects, mState);

		mFrustum = Frustum::create();

		// 须在 mState 等成员就绪后再同步尺寸：setSize 会调用 mState->viewport
		mWindow->emitCurrentFramebufferSize();
	}

	Renderer::~Renderer() noexcept {}

	bool Renderer::render(Scene::Ptr scene, Camera::Ptr camera) {
		//处理窗体消息，并且判断是否继续render
		//在process中处理键盘回调,如何哪个键位按了调用dirverwindow中的mKeyboardcallback
		if (!mWindow->processEvent()) {
			return false;
		}

		if (scene == nullptr) {
			assert(((void)"scene is nullptr error in ff::render", false));
			scene = mDummyScene; 
		}

		//1 更新场景数据
		scene->updateWorldMatrix(true, true);

		//camera的控制全在driverWindow的processEvent调用的回调函数中
		camera->updateWorldMatrix(true, true);


		//视锥体剪裁用
		auto projectionMatrix = camera->getProjectionMatrix();
		auto cameraInverseMatrix = camera->getWorldMatrixInverse();

		mCurrentViewMatrix = projectionMatrix * cameraInverseMatrix;

		//视锥体,通过pv矩阵，提取出六个裁剪面，后续判断只需要Ax+By+Cz+D > -radius即可
		mFrustum->setFromProjectionMatrix(mCurrentViewMatrix);

		//初始化清空光源列表
		mRenderState->init();
		//初始化渲染列表，就是清理了一下
		mRenderList->init();

		//scene当中的数据都是层级架构的树状数据，从这个结构，解析为一个线性列表
		//处理渲染列表，生成全部的driverAttribute(Vbo)
		projectObject(scene, 0, mSortObject);

		//调用完毕projectObject之后，所有可渲染物体&在视景体范围内的，都已经被压入到了RenderList当中
		//清理渲染列表缓存中没用到的指针，我感觉不清也行
		//11月20更新注释内容：错觉
		mRenderList->finish();

		//经过上述projectObject的流程，任何一个我们使用到的Attribute都已经成功的被解析成为了一个VBO
		//在上述流程中，每个Mesh的IndexAttribute并没有被解析为EBO

		if (mSortObject) {
			mRenderList->sort();
		}

		//make frame data
		//记录信息
		mInfos->reset();

		//renderScene
		//更新建设了一些与坐标系选择没有关系的uniform内容
		mRenderState->setupLights();
		
		//3 渲染场景
		//shadow
		//以后忘记了记得回来看这个注释,因为绑定renderTarget的时候是指针渲染完之后uniform自动就有了这个shadowmap
		mShadowMap->render(mRenderState, scene, camera); 

		//drawBackground and clear 
		//在渲染之前处理背景,颜色清理和cubeMap
		mBackground->render(mRenderList, scene);

		//渲染场景draw在这里,包含绑定VAO
		renderScene(mRenderList, scene, camera);

		return true;
	}



	void Renderer::swap() noexcept {
		mWindow->swap();
	}

	void Renderer::projectObject(const Object3D::Ptr& object, uint32_t groupOrder, bool sortObjects) noexcept {
		//当前需要被解析的物体，如果是不可见物体，那么连同其子节点一起都变为不可见状态
		if (!object->mVisible) return;

		glm::vec4 toolVec(1.0f);

		//对object进行了类型判断，并且分别做不同的处理 
		if (object->mIsGroup) {
			auto group = std::static_pointer_cast<Group>(object);
			groupOrder = group->mGroupOrder;
		}
		else if (object->mIsLight) {
			auto light = std::static_pointer_cast<Light>(object);
			mRenderState->pushLight(light);
			if (light->mCastShadow) {
				mRenderState->pushShadow(light);
			}
		}
		//如果是可渲染物体
		else if (object->mIsRenderableObject) {
			//骨骼
			if (object->mIsSkinnedMesh) {
				auto skinnedMesh = std::dynamic_pointer_cast<SkinnedMesh>(object);
				skinnedMesh->mSkeleton->update();
			}

			//如果需要在渲染列表当中对物体进行排序，则需要计算其z坐标值(深度值）
			if (mSortObject) {
				toolVec = glm::vec4(object->getWorldPosition(), 1.0f);
				toolVec = mCurrentViewMatrix * toolVec;
			}

			auto renderableObject = std::static_pointer_cast<RenderableObject>(object);

			//首先对object进行一次视景体剪裁测试
			if (mFrustum->intersectObject(renderableObject)) {

				//1 对object geometry attribute进行解析与更新
				//同时更新全部vbo
				auto geometry = mObjects->update(renderableObject);

				//2 拿出material
				auto material = renderableObject->getMaterial();

				mRenderList->push(
					renderableObject,
					geometry,
					material,
					groupOrder,
					toolVec.z);
			}
		}

		auto children = object->getChildren();
		for (auto& child : children) {
			projectObject(child, groupOrder, sortObjects);
		}
	}

	void Renderer::renderScene(
		const DriverRenderList::Ptr& currentRenderList,
		const Scene::Ptr& scene,
		const Camera::Ptr& camera
	) noexcept {
		const auto opaqueObjects = currentRenderList->getOpaques();
		const auto transparentObjects = currentRenderList->getTransparents();

		//设置场景相关的状态，可以在这里继续扩展很多场景相关设置
		mRenderState->setupLightsView(camera);
		// 离屏 FBO 须用当前 RT 尺寸；勿用 mViewport（窗口/默认 FB），否则设计分辨率 overlay/virtual（如 1920×1080）
		// 小于实际 framebuffer 时视口大于附件，几何画在纹理外，合成后整层不可见。
		if (mCurrentRenderTarget) {
			const float rtw = static_cast<float>(mCurrentRenderTarget->getWidth());
			const float rth = static_cast<float>(mCurrentRenderTarget->getHeight());
			mState->viewport(glm::vec4(0.0f, 0.0f, rtw, rth));
		} else {
			mState->viewport(mViewport);
		}

		//对两个渲染队列分别渲染，先渲染实体物体，再渲染透明物体
		//11月20日更新注释内容：
		//因为透明渲染队列已经排序
		//我感觉在之后将不透明的通过特殊方法排序，就能少处理program，从而提升性能
		if (!opaqueObjects.empty()) renderObjects(opaqueObjects, scene, camera);

		if (!transparentObjects.empty()) renderObjects(transparentObjects, scene, camera);

	}

	void Renderer::renderObjects(
		const std::vector<RenderItem::Ptr>& renderItems,
		const Scene::Ptr& scene,
		const Camera::Ptr& camera
	) noexcept {
		//对当前某一个渲染队列的渲染任务，进行一些必要的状态设置
		const auto overrideMaterial = scene->mIsScene ? scene->mOverrideMaterial : nullptr;

		for (const auto& renderItem : renderItems) {
			const auto object = renderItem->mObject;
			const auto geometry = renderItem->mGeometry;
			const auto material = overrideMaterial == nullptr ? renderItem->mMaterial : overrideMaterial;

			renderObject(object, scene, camera, geometry, material);
		}
	}

	void Renderer::renderObject(
		const RenderableObject::Ptr& object,
		const Scene::Ptr& scene,
		const Camera::Ptr& camera,
		const Geometry::Ptr& geometry,
		const Material::Ptr& material
	) noexcept {
		//渲染每一个物体之前，都可以进行一些状态的设置
		//当前只用于更行background的geometry因为错过了processObject
		object->onBeforeRender(this, scene.get(), camera.get());

		//需要传入Shader当中的重要uniform变量
		object->updateModelViewMatrix(camera->getWorldMatrixInverse());//WorldMatrix×ViewMatrix
		object->updateNormalMatrix();

		//deal with double side
		renderBufferDirect(object, scene, camera, geometry, material);
	}

	void Renderer::renderBufferDirect(
		const RenderableObject::Ptr& object,
		const Scene::Ptr& scene,
		const Camera::Ptr& camera,
		const Geometry::Ptr& geometry,
		const Material::Ptr& material
	) noexcept {
		auto _scene = scene;
		if (_scene == nullptr) _scene = mDummyScene;

		//index为内部ebo索引数组，为vector
		auto index = geometry->getIndex();
		auto position = geometry->getAttribute("position");

		//处理program
		if (material->mIsShaderMaterial) {
			auto program = setProgram(camera, _scene, geometry, std::static_pointer_cast<ShaderMaterial>(material), object);
		}
		else {
		    auto program = setProgram(camera, _scene, geometry, material, object);
		}


		//管理现在的管线开启什么
		mState->setMaterial(material);

		//1 生成并管理VAO
		//2 设置绑定状态
		//3 负责了VAO绑定状态的缓存
		mBindingStates->setup(geometry, index);

		//并没有存在实例绘制，后面记得写实例绘制
		//draw
		if (index) {
			glDrawElements(toGL(material->mDrawMode), index->getCount(), toGL(index->getDataType()), 0);
		}
		else {
			glDrawArrays(toGL(material->mDrawMode), 0, position->getCount());
		}

	}

	//1 OpenGL 是一个状态机系统
	//2 每一帧都会调用多个DrawCall
	//3 每一次DrawCall，OpenGL都会根据当前我们设置的各类状态，进行绘制
	//4 如果当前这一帧，需要绘制三个物体，就得调用三次DrawCall
	//5 绘制每一个物体之前，都必须对OpenGL的状态进行正确的设置（使用哪个VAO，使用哪一套Shader产生的Program，管线使用哪种）
	//6 对OpenGL的API调用是有开销的，所以能复用状态就复用。
	//7 复用状态：假设三个物体都用了同样的Program，则不需要做三次Program的绑定，只需要调用一次UseProgram，绘制三个物体
	//重要任务：
	//拼装所有本次绘制需要的Uniforms到一个outMap里面，然后进行统一的更新操作
	DriverProgram::Ptr Renderer::setProgram(
		const Camera::Ptr& camera,
		const Scene::Ptr& scene,
		const Geometry::Ptr& geometry,
		const Material::Ptr& material,
		const RenderableObject::Ptr& object
	) noexcept {

		auto lights = mRenderState->mLights;

		bool needsProgramChange = false;

		auto dMaterial = mMaterials->get(material);

		if (material->mVersion == dMaterial->mVersion) {

			if (material->mDiffuseMap != dMaterial->mDiffuseMap) {
				if (material->mDiffuseMap == nullptr || dMaterial->mDiffuseMap == nullptr) {
					needsProgramChange = true;
				}
			}

			if (material->mEnvMap != dMaterial->mEnvMap) {
				if (material->mEnvMap == nullptr || dMaterial->mEnvMap == nullptr) {
					needsProgramChange = true;
				}
			}

			if (material->mSphereEnvMap != dMaterial->mSphereEnvMap) {
				if (material->mSphereEnvMap == nullptr || dMaterial->mSphereEnvMap == nullptr) {
					needsProgramChange = true;
				}
			}

			if (material->mNormalMap != dMaterial->mNormalMap) {
				if (material->mNormalMap == nullptr || dMaterial->mNormalMap == nullptr) {
					needsProgramChange = true;
				}
			}

			if (material->mSpecularMap != dMaterial->mSpecularMap) {
				if (material->mSpecularMap == nullptr || dMaterial->mSpecularMap == nullptr) {
					needsProgramChange = true;
				}
			}

			if (material->mIsMeshPbrMaterial) {
				auto pbr = std::static_pointer_cast<MeshPbrMaterial>(material);
				if (pbr->mRoughnessMap != dMaterial->mRoughnessMap) {
					if (pbr->mRoughnessMap == nullptr || dMaterial->mRoughnessMap == nullptr)
						needsProgramChange = true;
				}
			}

			if (dMaterial->mLightsStateVersion != lights->mState.mVersion) {
				needsProgramChange = true;
			}

			if (object->mIsSkinnedMesh != dMaterial->mSkinning) {
				dMaterial->mSkinning = object->mIsSkinnedMesh;
				needsProgramChange = true;
			}

			if (object->mIsSkinnedMesh) {
				auto skinnedMesh = std::dynamic_pointer_cast<SkinnedMesh>(object);
				if (skinnedMesh->mSkeleton->mBones.size() != dMaterial->mMaxBones) {
					needsProgramChange = true;
					dMaterial->mMaxBones = skinnedMesh->mSkeleton->mBones.size();
				}
			}
		}
		else {
			needsProgramChange = true;
			dMaterial->mVersion = material->mVersion;
		}

		//如果第一次解析material，则mCurrentProgram一定是nullptr
		auto dprogram = dMaterial->mCurrentProgram; //这里是智能指针,不用引用一样
		if (needsProgramChange) {
			//生成，或者复用原来的Program，并且给出使用的Program
			dprogram = getProgram(material, scene, object);
		}

		bool refreshProgram = false; //这个变量没用
		//useProgram当中，如果更换了绑定的Program，就得更新Uniform
		if (mState->useProgram(dprogram->mProgram)) {
			refreshProgram = true;
		}

		//----------------------------------以上就是做完了Program的绑定工作-----------------------------------

		//----------------------------------展开对于Uniforms更新的工作-----------------------------------------

		//attention, 拷贝map,本uniforms也就是我们说的outMap，类型是UniformHandleMap
		//11月26日更新注释：
		//现在的uniforms内部只有键没有值，也就是说之前的getUniforms只能拿到键,
		//在shaderLib之中存在uniformHandleMap的键值对,其中没有值,只有当前shader的uniform变量名称
		//所以这个uniforms就成了OutMap
		//必须用拷贝：若用引用，每帧 insert(skeleton->mUniforms) 时 map::insert 不覆盖已有键，
		//boneMatrices 会一直保留首帧的旧值，导致骨骼动画卡在第一帧

		/*
		千万别用引用!!!!!!!!
		dont use & !!!!!!!
		*/
		auto uniforms = dMaterial->mUniforms;

		//DriverMaterial根据我们绘制需要的material，对uniforms进行了更新处理
		//11月26日更新注释：
		//根据上面的没有值，这个函数就是从matrial中拿出数据从而给uniforms值
		DriverMaterials::refreshMaterialUniforms(uniforms, material);

		bool needsLights = materialNeedsLights(material);//目前只有MeshPhongMaterial需要光照

		auto& lightUniforms = mRenderState->mLights->mState.mLightUniformHandles;

		//todo 相当于光照更新
		//如果本material需要光照，就得把光照相关的Uniforms合并进来
		if (needsLights) {
			makeLightsNeedUpdate(lightUniforms);
			uniforms.insert(lightUniforms.begin(), lightUniforms.end());
		}

		//bones
		if (object->mIsSkinnedMesh) {
			auto skinnedMesh = std::dynamic_pointer_cast<SkinnedMesh>(object);
			auto skeleton = skinnedMesh->mSkeleton;
			uniforms.insert(skeleton->mUniforms.begin(), skeleton->mUniforms.end());
		}

		//给OutMap键值对赋值
		uniforms["modelViewMatrix"].mValue = object->getModelViewMatrix();
		uniforms["modelViewMatrix"].mNeedsUpdate = true;

		uniforms["normalMatrix"].mValue = object->getNormalMatrix();
		uniforms["normalMatrix"].mNeedsUpdate = true;

		uniforms["projectionMatrix"].mValue = camera->getProjectionMatrix();
		uniforms["projectionMatrix"].mNeedsUpdate = true;

		uniforms["modelMatrix"].mValue = object->getWorldMatrix();
		uniforms["modelMatrix"].mNeedsUpdate = true;

		if (material->mIsMousePickMaterial) {
			uniforms["colorMousePick"].mValue = object->getMousePickColor();
			uniforms["colorMousePick"].mNeedsUpdate = true;
		}
		

		DebugLog::getInstance()->beginUpLoad(material->getType());

		//给OutMap当中的Uniform变量，进行统一的上传
		dprogram->uploadUniforms(uniforms, mTextures);

		DebugLog::getInstance()->end();

		return dprogram;
	}

	DriverProgram::Ptr Renderer::setProgram(
		const Camera::Ptr& camera,
		const Scene::Ptr& scene,
		const Geometry::Ptr& geometry,
		const ShaderMaterial::Ptr& material,
		const RenderableObject::Ptr& object
	) noexcept {

		auto dirMaterial = mMaterials->get(material);
		auto lights = mRenderState->mLights;

		bool needUpdateProgram = false;
		if (dirMaterial->fragPath == nullptr || dirMaterial->vertPath == nullptr) {
			needUpdateProgram = true;
		}
		else if (*(dirMaterial->fragPath) != material->mFragmentShaderPath || *(dirMaterial->vertPath) != material->mVertexShaderPath) {
			  needUpdateProgram = true;
		}

		if (dirMaterial->mLightsStateVersion != lights->mState.mVersion) {
			needUpdateProgram = true;
		}

		auto program = dirMaterial->mCurrentProgram;
		if (needUpdateProgram) {
			dirMaterial->vertPath = std::make_shared<std::string>(material->mVertexShaderPath);
			dirMaterial->fragPath = std::make_shared<std::string>(material->mFragmentShaderPath);
			//处理program
			DriverProgram::Parameters::Ptr paraP = mPrograms->getParameters(material, object, lights, mShadowMap);
		
			auto cacheKey = mPrograms->getProgramCacheKey(paraP);

			auto& programMap = dirMaterial->mPrograms;

			auto pIter = programMap.find(cacheKey);
			if (pIter != programMap.end()) {
				dirMaterial->mCurrentProgram = pIter->second;
				program = pIter->second;
			}
			else {
				program = mPrograms->acquireProgram(paraP, cacheKey);
				programMap.insert(std::make_pair(cacheKey, program));
				dirMaterial->mCurrentProgram = program;
			}

			//update light state
			dirMaterial->mNeedsLight = true;
			dirMaterial->mLightsStateVersion = lights->mState.mVersion;

		}

		mState->useProgram(dirMaterial->mCurrentProgram->mProgram);

		// ShaderMaterial 使用自身持有的 mUniforms 作为最新的 uniform 源，
		// 这样 setShaderUniforms 每帧更新的值可以正确上传。
		auto uniforms = material->mUniforms;

		auto& lightUniforms = mRenderState->mLights->mState.mLightUniformHandles;

		makeLightsNeedUpdate(lightUniforms);
		uniforms.insert(lightUniforms.begin(), lightUniforms.end());

		if (object->mIsSkinnedMesh) {
			auto skinnedMesh = std::dynamic_pointer_cast<SkinnedMesh>(object);
			auto skeleton = skinnedMesh->mSkeleton;
			uniforms.insert(skeleton->mUniforms.begin(), skeleton->mUniforms.end());
		}

		//给OutMap键值对赋值
		uniforms["modelViewMatrix"].mValue = object->getModelViewMatrix();
		uniforms["modelViewMatrix"].mNeedsUpdate = true;

		uniforms["normalMatrix"].mValue = object->getNormalMatrix();
		uniforms["normalMatrix"].mNeedsUpdate = true;

		uniforms["projectionMatrix"].mValue = camera->getProjectionMatrix();
		uniforms["projectionMatrix"].mNeedsUpdate = true;

		uniforms["modelMatrix"].mValue = object->getWorldMatrix();
		uniforms["modelMatrix"].mNeedsUpdate = true;


		program->uploadUniforms(uniforms, mTextures);

		DebugLog::getInstance()->end();

		return program;
	}

	DriverProgram::Ptr Renderer::getProgram(
		const Material::Ptr& material,
		const Scene::Ptr& scene,
		const RenderableObject::Ptr& object
	) noexcept {
		//2025年11月20日更新注释
		//现在代码逻辑是如果需要更新program就从当前drivermatrial的map中看看有没有一样的
		//但是driverMaterial的map中是存放局部一个material曾经用过的program
		//所以如果更新变成从driverPrograms存储全部的program中寻找
		//找到的可能性更大
		//从而提升效率
		//当然别忘了driverMaterial的局部map还是得存放一份的
		//未来更新一下试试吧
		DriverProgram::Ptr program = nullptr;

		//driverMatrial   
		auto dMaterial = mMaterials->get(material);
		auto lights = mRenderState->mLights;

		//将以前用过的DriverPrograms取出来，是一个map的引用,内部图存放了曾经用过的DriverProgram
		auto& programs = dMaterial->mPrograms;

		//mPrograms是DriverPrograms，通过下方的接口，生成本个RenderItem的Parameters
		auto parameters = mPrograms->getParameters(material, object, lights, mShadowMap);

		//通过Parameters计算一个哈希值
		auto cacheKey = mPrograms->getProgramCacheKey(parameters);

		//从用过的DriverPrograms里面，找找看，是否有这个类型的DriverProgram,如果找到就使用
		auto pIter = programs.find(cacheKey);
		if (pIter != programs.end()) {
			dMaterial->mCurrentProgram = pIter->second;
			dMaterial->mUniforms = mPrograms->getUniforms(material);
			program = pIter->second;
		}
		else {
			//根据Material的类型不同，取得其对应的特殊Uniform的map集合，即UniformHandleMap
			dMaterial->mUniforms = mPrograms->getUniforms(material);

			//如果在曾经使用过的DriverPrograms里面没找到，那么就得重新生成一个
			program = mPrograms->acquireProgram(parameters, cacheKey);

			//得到了一个DriverProgram，就得存放在当前DriverMaterial的曾经使用Map当中
			programs.insert(std::make_pair(cacheKey, program));

			dMaterial->mCurrentProgram = program;
		}

		updateCommonMaterialProperties(material, parameters);

		//update light state
		dMaterial->mNeedsLight = materialNeedsLights(material);
		dMaterial->mLightsStateVersion = lights->mState.mVersion;

		return program;
	}

	//统一了本Material跟其对应的DriverMaterial的关键变量，从而在下一帧的时候，不会needsProgramChange
	void Renderer::updateCommonMaterialProperties(
		const Material::Ptr& material,
		const DriverProgram::Parameters::Ptr& parameters) noexcept
	{
		auto dMaterial = mMaterials->get(material);

		dMaterial->mInstancing = parameters->mInstancing;
		dMaterial->mDiffuseMap = material->mDiffuseMap;
		dMaterial->mEnvMap = material->mEnvMap;
		dMaterial->mNormalMap = material->mNormalMap;
		dMaterial->mSphereEnvMap = material->mSphereEnvMap;
		dMaterial->mSpecularMap = material->mSpecularMap;
		if (material->mIsMeshPbrMaterial) {
			auto pbr = std::static_pointer_cast<MeshPbrMaterial>(material);
			dMaterial->mRoughnessMap = pbr->mRoughnessMap;
		} else {
			dMaterial->mRoughnessMap = nullptr;
		}
	}

	bool Renderer::materialNeedsLights(const Material::Ptr& material) noexcept {
		if (material->mIsMeshPhongMaterial || material->mIsMeshPbrMaterial) {
			return true;
		}

		return false;
	}

	void Renderer::makeLightsNeedUpdate(UniformHandleMap& lightsUniformMap) noexcept {
		for (auto& iter : lightsUniformMap) {
			iter.second.mNeedsUpdate = true;
		}
	}

	void Renderer::syncFramebufferSizeFromWindow() noexcept {
		if (!mWindow || mWindow->getWindow() == nullptr) return;
		int w = 0, h = 0;
		glfwGetFramebufferSize(mWindow->getWindow(), &w, &h);
		if (w > 0 && h > 0 && (w != mWidth || h != mHeight))
			setSize(w, h);
	}

	void Renderer::setSize(int width, int height) noexcept {
		mWidth = width;
		mHeight = height;

		mViewport.z = width;
		mViewport.w = height;

		mState->viewport(mViewport);

		//pay attention: we should deal with custom-renderTarget resizing in application
		if (mOnSizeCallback) {
			//真正的调用了外界注册回调的接口
			mOnSizeCallback(width, height);
		}
	}

	void Renderer::setRenderTarget(const RenderTarget::Ptr& renderTarget) noexcept {
		mCurrentRenderTarget = renderTarget;

		//如果RenderTarget是空，说明使用默认的RenderTarget
		if (renderTarget == nullptr) {
			//glViewport(0, 0,this->mWidth,this->mHeight);// <---
			//glfwWindowHint(GLFW_DEPTH_BITS, 24); //配置深度缓冲???
			//std::cout << "切换缓冲---------------------------------------------------" << std::endl;
			mState->bindFrameBuffer(0);
			//mViewport = glm::vec4(0.0f,0.0f,mWidth,mHeight);
			/*glm::vec4 viewPort = glm::vec4(0, 0, mWindow, mHeight);
			mState->viewport(viewPort);*/

			glm::vec4 nowViewPort = glm::vec4(0, 0, mWidth, mHeight);
			//mViewport = nowViewPort;
			mState->viewport(nowViewPort);
			return;
		}
        
		//拿出来DriverRenderTarget
		auto dRenderTarget = mRenderTargets->get(renderTarget);

		/*
		* 这里注意一下左上角起始点是0,0现在没有特殊需求我先不写
		*/
		

		//如果当前的RenderTarget还没有被创建，则将创建任务丢给DriverTextures
		if ( !dRenderTarget->mFrameBuffer ) {
			mTextures->setupRenderTarget(renderTarget);
		}
		mState->bindFrameBuffer(dRenderTarget->mFrameBuffer);
	    //mViewport = glm::vec4(0, 0, renderTarget->getWidth(), renderTarget->getHeight());
		/*glm::vec4 viewPort = glm::vec4(0, 0, renderTarget->getWidth(), renderTarget->getHeight());
		mState->viewport(viewPort);*/

		glm::vec4 nowViewPort = glm::vec4(0, 0, renderTarget->getWidth(), renderTarget->getHeight());
		mState->viewport(nowViewPort);
		//mViewport = nowViewPort;
	}

	RenderTarget::Ptr Renderer::getRenderTarget() const noexcept {
		return mCurrentRenderTarget;
	}

	void Renderer::setClearColor(float r, float g, float b, float a) noexcept {
		mState->setClearColor(r, g, b, a);
	}

	glm::vec4 Renderer::getClearColor() const noexcept {
		return mState->getClearColor();
	}

	void Renderer::clear(bool color, bool depth, bool stencil) noexcept {
		//清理缓冲
		GLbitfield bits = 0;

		if (color) bits |= GL_COLOR_BUFFER_BIT;
		if (depth) bits |= GL_DEPTH_BUFFER_BIT;
		if (stencil) bits |= GL_STENCIL_BUFFER_BIT;

		glClear(bits);
	}

	void Renderer::enableShadow(bool enable) noexcept {
		mShadowMap->mEnabled = enable;
	}

	//为何不直接使用driverWindow的set函数进行回调设置呢？
	//窗体大小的变化会影响咱们renderer的状态,比如视口viewport需要跟随设置变化
	void Renderer::setFrameSizeCallBack(const OnSizeCallback& callback) noexcept {
		mOnSizeCallback = callback;
	}

	void Renderer::setMouseMoveCallBack(const DriverWindow::MouseMoveCallback& callback) noexcept {
		mWindow->setMouseMoveCallBack(callback);
	}

	void Renderer::setMouseActionCallback(const DriverWindow::MouseActionCallback& callback) noexcept {
		mWindow->setMouseActionCallback(callback);
	}

	void Renderer::setKeyboardActionCallBack(const DriverWindow::KeyboardActionCallback& callback) noexcept {
		mWindow->setKeyboardActionCallBack(callback);
	}

	unsigned int Renderer::getFrameBufferId(const RenderTarget::Ptr& renderTarget) const noexcept {
		if (!renderTarget || !mRenderTargets) return 0;
		auto d = mRenderTargets->get(renderTarget);
		return d ? d->mFrameBuffer : 0;
	}

	unsigned int Renderer::getTextureGpuHandle(const Texture::Ptr& texture) noexcept {
		if (!texture || !mTextures) return 0u;
		mTextures->bindTexture(texture, GL_TEXTURE0);
		auto dt = mTextures->get(texture);
		return dt ? static_cast<unsigned int>(dt->mHandle) : 0u;
	}

	void Renderer::ensureScreenQuadResources() noexcept {
		if (mScreenQuadGeometry)
			return;
		mScreenQuadGeometry = Geometry::create();
		const std::vector<float> pos = { -1.0f, -1.0f, 0.0f, 1.0f, -1.0f, 0.0f, -1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f };
		const std::vector<float> uv = { 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f };
		mScreenQuadGeometry->setAttribute("position", Attributef::create(pos, 3));
		mScreenQuadGeometry->setAttribute("uv", Attributef::create(uv, 2));
		const std::vector<uint32_t> idx = { 0u, 1u, 2u, 1u, 3u, 2u };
		mScreenQuadGeometry->setIndex(Attributei::create(idx, 1));

		auto mat = MeshScreenSpaceMaterial::create();
		mat->mTransparent = true;
		mat->mDepthTest = false;
		mat->mDepthWrite = false;
		mat->mSide = Side::DoubleSide;

		mScreenQuadMesh = Mesh::create(mScreenQuadGeometry, mat);
		mScreenQuadCamera = Camera::create();
		mScreenQuadCamera->setProjectionMatrix(glm::mat4(1.0f));
	}

	void Renderer::drawDirectScreenSpaceQuad(const Texture::Ptr& tex, float opacity) noexcept {
		if (!tex)
			return;
		ensureScreenQuadResources();
		auto mat = std::static_pointer_cast<MeshScreenSpaceMaterial>(mScreenQuadMesh->getMaterial());
		mat->mDiffuseMap = tex;
		mat->mOpacity = opacity;
		mat->mTransparent = true;
		mat->mNeedsUpdate = true;
		mScreenQuadMesh->updateModelViewMatrix(mScreenQuadCamera->getWorldMatrixInverse());
		mScreenQuadMesh->updateNormalMatrix();
		renderBufferDirect(mScreenQuadMesh, mDummyScene, mScreenQuadCamera, mScreenQuadGeometry, mat);
	}

	void Renderer::blitFramebuffer(const RenderTarget::Ptr& src, const RenderTarget::Ptr& dst, int dstX, int dstY, int dstW, int dstH, bool copyDepth) {
		if (!src || !mRenderTargets || !mTextures) return;
		// Match setRenderTarget: GPU FBO may not exist until first bind; blit targets are often never setRenderTarget'd
		auto ensureFbo = [this](const RenderTarget::Ptr& rt) -> GLuint {
			if (!rt) return 0u;
			auto d = mRenderTargets->get(rt);
			if (!d) return 0u;
			if (!d->mFrameBuffer)
				mTextures->setupRenderTarget(rt);
			return d->mFrameBuffer;
		};
		const GLuint srcFbo = ensureFbo(src);
		if (!srcFbo) return;
		const int sw = static_cast<int>(src->getWidth()), sh = static_cast<int>(src->getHeight());
		if (sw <= 0 || sh <= 0 || dstW <= 0 || dstH <= 0) return;
		GLuint dstFbo = 0;
		if (dst) {
			dstFbo = ensureFbo(dst);
			if (!dstFbo) return;
		}
		glBindFramebuffer(GL_READ_FRAMEBUFFER, srcFbo);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, dstFbo);
		glBlitFramebuffer(0, 0, sw, sh, dstX, dstY, dstX + dstW, dstY + dstH, GL_COLOR_BUFFER_BIT, GL_LINEAR);
		if (copyDepth)
			glBlitFramebuffer(0, 0, sw, sh, dstX, dstY, dstX + dstW, dstY + dstH, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
	}
}