#include "driverBackground.h"
#include "../../geometries/boxGeometry.h"
#include "../../material/cubeMaterial.h"
#include "../../camera/camera.h"
#include "../renderer.h"

namespace ff {

	DriverBackground::DriverBackground(Renderer* renderer, const DriverObjects::Ptr& objects) noexcept {
		mRenderer = renderer;
		mObjects = objects;
	}

	DriverBackground::~DriverBackground() noexcept {
	}

	//void DriverBackground::render(const DriverRenderList::Ptr& renderList, const Scene::Ptr& scene) {
	//	//clear renderer
	//	if (mRenderer->mAutoClear) {
	//		mRenderer->clear();
	//	}

	//	//prepare background
	//	//将CubeTexture取出 ,赋值给background
	//	//就是cubeTexture
	//	auto background = scene->mBackground; //获取天空盒在这里,现在要改球形天空盒
	//	if (background == nullptr) {
	//		return;
	//	}

	//	//构造用于绘制天空盒（CubeMap）的立方体Mesh
	//	if (mBoxMesh == nullptr) {
	//		//构建一个1*1*1 的boxGeometry
	//		auto geometry = BoxGeometry::create(1.0f, 1.0f, 1.0f);
	//		//去除一定vbo,防止shaderChunk报错
	//		geometry->deleteAttribute("normal");
	//		geometry->deleteAttribute("uv");

	//		//2026,1月29更新 ,为了加入球形天空盒,这里要检擦是不是球形天空盒
	//		auto material = CubeMaterial::create();
	//		material->mSide = Side::BackSide;
	//		material->mEnvMap = background;

	//		mBoxMesh = Mesh::create(geometry, material);

	//		//当前的mBoxMesh，仍然处于世界坐标系的（000）位置，这个box需要跟着Camera移动。
	//		//在这个mBoxMesh进行绘制之前，做这个变换操作
	//		//lamda表达式
	//		mBoxMesh->mOnBeforeRenderCallback = [&](Renderer* render, Scene* scene, Camera* camera) {
	//			mBoxMesh->setPosition(camera->getWorldPosition());
	//			mBoxMesh->updateWorldMatrix();
	//		};

	//		//在这里要单独对这个mesh进行一次解析，创建其VBO等
	//		//dirverObject
	//		mObjects->update(mBoxMesh);
	//	}

	//	//处理渲染列表
	//	renderList->push(mBoxMesh, mBoxMesh->getGeometry(), mBoxMesh->getMaterial(), 0, 0);
	//}

	//2026 1 29 重构
	void DriverBackground::render(const DriverRenderList::Ptr& renderList, const Scene::Ptr& scene) {
		//clear renderer
		if (mRenderer->mAutoClear) {
			mRenderer->clear();
		}

		//prepare background
		//将CubeTexture取出 ,赋值给background
		//就是cubeTexture
		auto background = scene->mBackground; //获取天空盒在这里,现在要改球形天空盒
		bool needUpdateBackground = scene->mNeedUpdateBackground;
		if (needUpdateBackground) {

			//std::cout << "需要更新背景" << std::endl;
			removeBoxMesh();
			scene->mNeedUpdateBackground = false;
		}

		//改成visit更好但是逻辑太复杂了,留给未来吧
		if ( std::holds_alternative<std::monostate>(background) )
		{
			//std::cout << "需要更新背景 -> 1" << std::endl;
			return ; //无类型直接返回 
		}
		//构造用于绘制天空盒（CubeMap）的立方体Mesh
		else if (mBoxMesh == nullptr && std::holds_alternative<CubeTexture::Ptr>(background)) {
			//std::cout << "需要更新背景 -> 2" << std::endl;
			auto geometry = BoxGeometry::create(1.0f, 1.0f, 1.0f);
			geometry->deleteAttribute("normal");
			geometry->deleteAttribute("uv");

			auto material = CubeMaterial::create();
			material->mSide = Side::BackSide;
			material->mEnvMap = std::get<CubeTexture::Ptr>(background);
			mBoxMesh = Mesh::create(geometry, material);

			mBoxMesh->mOnBeforeRenderCallback = [&](Renderer* render, Scene* scene, Camera* camera) {
				mBoxMesh->setPosition(camera->getWorldPosition());
				mBoxMesh->updateWorldMatrix();
			};

			mObjects->update(mBoxMesh);
		}
		else if (mBoxMesh == nullptr && std::holds_alternative<Texture::Ptr>(background)) {
			//std::cout << "需要更新背景 -> 3" << std::endl;
			auto geometry = BoxGeometry::create(1.0f, 1.0f, 1.0f);
			geometry->deleteAttribute("normal");
			geometry->deleteAttribute("uv");

			auto material = SphereCubeMaterial::create();
			material->mSide = Side::BackSide;
			material->mSphereEnvMap = std::get<Texture::Ptr>(background);
			mBoxMesh = Mesh::create(geometry, material);

			mBoxMesh->mOnBeforeRenderCallback = [&](Renderer* render, Scene* scene, Camera* camera) {
				mBoxMesh->setPosition(camera->getWorldPosition());
				mBoxMesh->updateWorldMatrix();
			};

			mObjects->update(mBoxMesh);

		}
		//处理渲染列表
		renderList->push(mBoxMesh, mBoxMesh->getGeometry(), mBoxMesh->getMaterial(), 0, 0);
	}


}