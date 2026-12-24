#pragma once
#include "../../global/base.h"
#include "../../scene/scene.h"
#include "../../tools/identity.h"
#include "../renderer.h"
#include "../../material/mousePickMaterial.h"
#include "../renderTarget.h"

namespace ff {
	class MousePick {
		/*
		* 更好的完成鼠标点选, 2026年2月4日更新
		* 现在只能处理一个scene哦
		* 
		* 2026 年 2 月 12日更新, 子节点所有权不能更改,会导致bug
		*/
	public:
		
		MousePick(){}
		~MousePick(){}

		using Ptr = std::shared_ptr<MousePick>;
		static Ptr create() {
			return std::make_shared<MousePick>();
		}

		void clearCache() {
			for (auto& cache : mCacheObjects) {
				cache.second.object->setMousePickable(glm::vec3(0.0));
				IdColor::destroyColor(cache.second.moucePickColor);
			}
			mCacheObjects.clear();
		}

		Object3D::Ptr getObject(uint32_t id) {

			if (auto it = mCacheObjects.find(id);
				it != mCacheObjects.end()) {
				return it->second.object;
			}
			std::cout << "no find id in mousePick getObject" << std::endl;
			return nullptr;
		}
		void setID(Object3D::Ptr object ,uint32_t id) {
			//子节点也需要设置这个颜色
			if (auto it = mCacheObjects.find(id);
				it != mCacheObjects.end()) {
				std::cout << "object id error in mousePick -> setID in mousePick setID" << std::endl;
				return ;
			}
		    
			glm::vec3 compareColor;
			object->setMousePickable(compareColor);

			mCacheObjects.emplace(id,CacheObject(compareColor, object));
		}

		void removeID(uint32_t id) {

			if (auto it = mCacheObjects.find(id);
				it != mCacheObjects.end()) {
				it->second.object->setMousePickable(glm::vec3(-1.0f));
				IdColor::destroyColor(it->second.moucePickColor);
				mCacheObjects.erase(it);
				return;
			}
			std::cout << "no id in mousePick removeID" << std::endl;
			return;
		}

		uint32_t renderMousePick(Renderer::Ptr renderer , Scene::Ptr scene,Camera::Ptr camera , float mouseX , float mouseY,RenderTarget::Ptr renderTarget) {

			if (!renderer || !scene || !camera) {
				std::cout << "renderer/scene/camera is null in renderMousePick" << std::endl;
				return 0;
			}

			renderer->enableShadow(false);
			renderer->setRenderTarget(renderTarget);
			Scene::Ptr mScene = Scene::create();
			/*
			* 正确想法应该是使用processSceneObject,但是现在是智能指针,父节点是weak,会导致摧毁父节点
			* 所以正确的方向是拷贝一份存储进去,
			* 现在用一个新场景然后加入一个子场景会渲染所有的场景,性能会下降,以后在改
			* 
			* 问题 1 天空盒会阻挡颜色shader
			* 
			* 问题 2 骨骼动画不支持,因为骨骼动画矩阵要从assimploader里面读取,太麻烦了,
			* 
			* 问题 3 智能指针不能拷贝,导致object等东西无法分离,否则指针会错乱, 核心问题,无语
			*/

			mScene->addChild(scene);  
			//processSceneObject(scene, mScene);

			mScene->mOverrideMaterial = MousePickMaterial::create();
			
			//scene->mOverrideMaterial = MousePickMaterial::create();
			if (!renderer->render(mScene, camera)) {
				return 0;
			}

			/*if (!renderer->render(scene, camera)) {
				return 0;
			}*/


			uint8_t pixelData[3] = { 0, 0, 0 };

			int X = static_cast<int>(mouseX);
			int Y = static_cast<int>(renderer->mHeight - mouseY - 1);

			// glPixelStorei(GL_PACK_ALIGNMENT, 1);  // <---------------像素对齐,出错打开试试

			glReadPixels(
				X,          // FBO坐标x（转换后的鼠标x）
				Y,          // FBO坐标y（转换后的鼠标y）
				1,          // 读取宽度：仅需鼠标位置1个像素
				1,          // 读取高度：仅需鼠标位置1个像素
				GL_RGB,     // 像素格式：匹配Shader输出的vec3(u_PickColor)，无alpha通道
				GL_UNSIGNED_BYTE, // 数据类型：CPU端存储0-255整数，与分配的唯一颜色格式一致
				pixelData   // CPU内存地址：接收GPU拷贝的像素数据
			);

			/*
			* 这里遍历了整个哈希表,效率有点拉,未来改吧
			*/
            renderer->setRenderTarget(nullptr);
			//scene->mOverrideMaterial = nullptr;
			renderer->setClearColor(0.0f, 0.0f, 0.0f, 1.0f);
			renderer->enableShadow(true);

			glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);

			for (auto& cache : mCacheObjects) {
				auto color = cache.second.moucePickColor;
				/*uint8_t colorR = color.r;
				uint8_t colorG = color.g;
				uint8_t colorB = color.b;*/

				uint8_t colorR = static_cast<uint8_t>(color.r * 255.0f);
				uint8_t colorG = static_cast<uint8_t>(color.g * 255.0f);
				uint8_t colorB = static_cast<uint8_t>(color.b * 255.0f);
				
				if(colorR == pixelData[0] && colorG == pixelData[1] && colorB == pixelData[2])
				{
					return cache.first;
				}

			}

			return 0;  
		}

	public:
		uint32_t renderMousePick(Renderer::Ptr renderer, Scene::Ptr scene, Camera::Ptr camera, float mouseX, float mouseY) {

			if (!renderer || !scene || !camera) {
				std::cout << "renderer/scene/camera is null in renderMousePick" << std::endl;
				return 0;
			}
			Scene::Ptr mScene = Scene::create();
			//glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
			/*
			* 正确想法应该是使用processSceneObject,但是现在是智能指针,父节点是weak,会导致摧毁父节点
			* 所以正确的方向是拷贝一份存储进去,
			* 现在用一个新场景然后加入一个子场景会渲染所有的场景,性能会下降,以后在改
			*
			* 问题 1 天空盒会阻挡颜色shader
			*
			* 问题 2 骨骼动画不支持,因为骨骼动画矩阵要从assimploader里面读取,太麻烦了,
			*
			* 问题 3 智能指针不能拷贝,导致object等东西无法分离,否则指针会错乱, 核心问题,无语
			*/
			//renderer->mState->viewport(glm::vec4(0.0f, 0.0f, renderer->mWidth, renderer->mHeight));
			mScene->addChild(scene);
			//processSceneObject(scene, mScene);

			mScene->mOverrideMaterial = MousePickMaterial::create();

			//scene->mOverrideMaterial = MousePickMaterial::create();
			if (!renderer->render(mScene, camera)) {
				return 0;
			}

			/*if (!renderer->render(scene, camera)) {
				return 0;
			}*/

			//renderer->mState->viewport(glm::vec4(0.0f, 0.0f, renderer->mWidth, renderer->mHeight));

			uint8_t pixelData[3] = { 0, 0, 0 };

			int X = static_cast<int>(mouseX);
			int Y = static_cast<int>(renderer->mHeight - mouseY - 1);

			// glPixelStorei(GL_PACK_ALIGNMENT, 1);  // <---------------像素对齐,出错打开试试

			glReadPixels(
				X,          // FBO坐标x（转换后的鼠标x）
				Y,          // FBO坐标y（转换后的鼠标y）
				1,          // 读取宽度：仅需鼠标位置1个像素
				1,          // 读取高度：仅需鼠标位置1个像素
				GL_RGB,     // 像素格式：匹配Shader输出的vec3(u_PickColor)，无alpha通道
				GL_UNSIGNED_BYTE, // 数据类型：CPU端存储0-255整数，与分配的唯一颜色格式一致
				pixelData   // CPU内存地址：接收GPU拷贝的像素数据
			);

			/*
			* 这里遍历了整个哈希表,效率有点拉,未来改吧
			*/

			//scene->mOverrideMaterial = nullptr;
			renderer->setClearColor(0.0f, 0.0f, 0.0f, 1.0f);
			renderer->enableShadow(true);

			//glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);

			for (auto& cache : mCacheObjects) {
				auto color = cache.second.moucePickColor;
				/*uint8_t colorR = color.r;
				uint8_t colorG = color.g;
				uint8_t colorB = color.b;*/

				uint8_t colorR = static_cast<uint8_t>(color.r * 255.0f);
				uint8_t colorG = static_cast<uint8_t>(color.g * 255.0f);
				uint8_t colorB = static_cast<uint8_t>(color.b * 255.0f);

				if (colorR == pixelData[0] && colorG == pixelData[1] && colorB == pixelData[2])
				{
					return cache.first;
				}

			}

			return 0;
		}

	private:

		void processSceneObject(Object3D::Ptr node,Scene::Ptr mScene) {
			/*
			* 递归将每一个scene中的object加入到自己的scene上
			*/

			if (!node || !mScene) {
				return;
			}

			//这里必须用拷贝,否则会破坏原场景父节点


			auto& it = node->getChildren();
			if (it.empty()) return;

			for (auto& iter : it) {
				if (!iter) {
					continue;
				}

				if (iter->mMouseColor != glm::vec3(-1.0f)) {
					mScene->addChild(iter); //绝对不能用addChild
				}

				processSceneObject(iter,mScene);
			}
		}

		struct CacheObject
		{
			glm::vec3 moucePickColor{ 0.0f };
			Object3D::Ptr object{nullptr}; 

			CacheObject(){}
			CacheObject(glm::vec3 _color,Object3D::Ptr _object): moucePickColor(_color),object(_object){}
		};
		std::unordered_map<uint32_t,CacheObject> mCacheObjects;
	};
}