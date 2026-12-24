//#include "../../../gameCore.h"
//
///*
//*  更好的UI处理器
//*/
//
//class SpriteG{
//public:
//	using Ptr = std::shared_ptr<SpriteG>;
//	static Ptr create() {
//		return std::make_shared<SpriteG>();
//	}
//
//	void initSprite(Scene::Ptr _scene , Camera::Ptr _camera){
//		if (_scene == nullptr || _camera == nullptr) {
//			assertm("scene nullptr or camera nullptr in initSprite_GG",false);//强制截断
//		}
//		mScene = _scene;
//		mCamera = _camera;
//		mScene->addChild(mCamera);
//		mSpriteMap.clear();
//	}
//	Object3D::Ptr createSprite
//	( //创建
//		string name ,
//		f32 w = 1.0f,
//		f32 h = 1.0f,
//		f32 x = 1.0f,
//		f32 y = 1.0f,
//		f32 z = 1.0f,
//		string path = "assets/textures/defaultTexture.jpg"
//	) {
//		/*
//		* 因为透视投影矩阵和camera的屏幕比例不好确定,加上near,far太费劲了,这里直接用pos
//		*/
//		PlaneGeometry::Ptr geo = PlaneGeometry::create(w,h,1.0f,1.0f);
//		MeshBasicMaterial::Ptr mat = MeshBasicMaterial::create();
//		Texture::Ptr tex = TextureLoader::load(path);
//		mat -> mDiffuseMap = tex;
//		mat -> mTransparent = true;
//
//		if(z >= 0.0f) {
//			z = -z;
//		}
//
//		vec3 pos = vec3(x, y, z);
//		Mesh::Ptr sprite = Mesh::create(geo, mat);
//		sprite->mName = name;
//
//		// ensure camera/scene available
//		if (mCamera == nullptr) {
//			// try to attach to scene if camera missing
//			if (mScene != nullptr) {
//				mScene->addChild(sprite);
//			}
//			else {
//				// both are null, this is a critical error
//				assertm("mCamera and mScene are both nullptr in createSprite", false);
//				return nullptr;
//			}
//		}
//		else {
//			// camera exists -> attach to camera
//			mCamera->addChild(sprite);
//		}
//		// set the position after attached
//		sprite->setPosition(pos);
//		
//		if (auto it = mSpriteMap.find(name);
//			it != mSpriteMap.end()) {
//			assertm("error have uiName in initSprite", false);
//		}
//		mSpriteMap.emplace(name, sprite);
//
//		return sprite;
//	}
//
//	void addSprite(Object3D::Ptr obj) {
//		if (obj == nullptr) return;
//		if (mCamera != nullptr) {
//			mCamera->addChild(obj);
//		}
//		else if (mScene != nullptr) {
//			mScene->addChild(obj);
//		}
//		else {
//			assertm("addSprite: both mCamera and mScene are nullptr", false);
//		}
//	}
//
//	//删除 时间复杂度有点高,谨慎使用吧,
//	void removeSprite(Object3D::Ptr sprite) {
//		mVistedDoRemove = false;
//		doRemove(mCamera, sprite);
//	}
//
//private:
//	void doRemove(Object3D::Ptr now , Object3D::Ptr target) {
//
//		if (now == nullptr || target == nullptr || mVistedDoRemove) {
//			return;
//		}
//		auto& childs = now->getMChildren();
//		if (childs.empty()) {
//			return ;
//		}
//		auto it = std::find(childs.begin(), childs.end(), target);
//		if (it != childs.end()) {
//			auto& name = (*it)->mName;
//			childs.erase(it);
//			
//			if (auto iter = mSpriteMap.find(name);
//				iter != mSpriteMap.end()) {
//				mSpriteMap.erase(iter);
//			}
//			else {
//				assertm("error in removeSprite doRemove", false);
//			}
//			
//			mVistedDoRemove = true;
//			return;
//		}
//
//		for (auto& chi : childs) {
//			doRemove(chi, target);
//		}
//	}
//private:
//	bool mVistedDoRemove = false;
//	unordered_map<string, Mesh::Ptr> mSpriteMap;
//	Scene::Ptr mScene;
//	Camera::Ptr mCamera;
//};