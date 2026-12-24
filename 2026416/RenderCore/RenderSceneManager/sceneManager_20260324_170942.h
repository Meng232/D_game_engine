#pragma once
#include "../../../gameCore.h"
#include "../core.h"
#include "../RenderMeshOverlayManager/meshOverlayManager.h"
#include "../../ff/animation/animationAction.h"
#include <optional>

namespace RC {
	//场景总管理器

	/*
	*  有个核心问题就是市面上的渲染引擎基本全部都是场景树架构
	*/

	enum class MaterialType
	{
		Phong,
		PBR,
		Basic,
		Custom
	};

	enum class MaterialInfo
	{
		DiffuseMap,
		NormulMap,
		Option
	};

	class RenderCore;
	class SceneManager : private Core{

	public:

		friend RenderCore;
		SceneManager() = default;
		~SceneManager() = default;

		using Ptr = std::shared_ptr<SceneManager>;
		static Ptr create() 
		{
			return std::make_shared<SceneManager>();
		}

	public:
		//记录场景判断是否需要更新
		struct Geometry_STATE {
			bool isOpen = false;

			template<typename T>
			struct GeoVbo 
			{
				std::string name = "";
				i32 size = 0;
				std::vector<T> data = {};
			};

			using VboInfo = std::variant<GeoVbo<u32>, GeoVbo<f32>>;
			std::vector<VboInfo> vbos = {};
			std::vector<u32> ebo = {};

		};
		//

		using UniformValue = std::variant
		<
			float, int, bool, std::string,
			std::array<float, 2>, std::array<int, 2>, std::array<bool, 2>,
			std::array<float, 3>, std::array<int, 3>, std::array<bool, 3>,
			std::array<float, 16> // mat4
		>;

		//与渲染引擎信息对标

		using UniformKey = std::variant
		<
			std::string, //自定义uniform
			MaterialInfo //固定信息uniform
		>;

		struct Material_STATE 
		{
			bool isOpen = false;
			MaterialType type = MaterialType::Basic;
			
			std::vector<std::pair<UniformKey, UniformValue > > Unifroms;
		};

		struct DirectionLight_STATE 
		{
			bool isOpen = false;
			bool isOpenShadowMap = false;
			glm::vec3 pos = glm::vec3(0.0f);
			glm::vec3 dir = glm::vec3(1.0f);
			glm::vec3 color = glm::vec3(0.0f);
			f32 instanse = 1.0f;
		};

		struct AmbientLight_STATE 
		{
			bool isOpen = false;
			glm::vec3 color = glm::vec3(0.0f);
		};

		struct SceneBackground_STATE {
			bool mNeedUpdate = false;
			std::vector<std::string> path;
		};

		bool init();
		bool clearState();
		bool createObject(u32 id, std::optional<Core::SceneInfo::Ptr> sceneOverride = std::nullopt);
		bool createDirctionLight(u32 id, std::optional<Core::SceneInfo::Ptr> sceneOverride = std::nullopt);
		bool createAmbientLight(u32 id, std::optional<Core::SceneInfo::Ptr> sceneOverride = std::nullopt);
		bool readObject(std::string path, u32 id, std::optional<Core::SceneInfo::Ptr> sceneOverride = std::nullopt);
		/// 创建 2D 平面（Plane）+ 纹理，用于 overlay 伪造 2D UI
		bool create2DPlaneWithTexture(const std::string& texPath, u32 id, f32 x, f32 y, f32 z, f32 width, f32 height, std::optional<Core::SceneInfo::Ptr> sceneOverride = std::nullopt);
		bool processBackground();
		void ensureEmptyGroup(u32 id, std::optional<Core::SceneInfo::Ptr> sceneOverride = std::nullopt);
		void setObjectPosition(f32 x,f32 y,f32 z,u32 id);
		void setObjectRotate(f32 x, f32 y, f32 z, u32 id);
		void setScale(f32 x, f32 y, f32 z, u32 id);

		bool hasAnimations(u32 entityId) const;
		void registerActiveAnimation(u32 entityId, u32 clipIndex, const std::string& clipName, float crossfadeDuration);
		void unregisterActiveAnimations(const std::vector<u32>& entityIds);
		std::vector<u32> getActiveAnimationEntityIds() const;
		void syncAnimationData(u32 entityId, float time, u32 clipIndex, const std::string& clipName, float crossfadeDuration);
		void update();
	private:
		struct ActiveAnimationEntry {
			u32 entityId;
			u32 clipIndex;
			std::string clipName;
			ff::AnimationAction::Ptr action;
			float time{ 0.0f };
			float crossfadeDuration;
		};
		std::unordered_map<u32, ActiveAnimationEntry> mActiveAnimations;


        ff::Geometry::Ptr createGeo(); 
		ff::Material::Ptr createMaterial();

	public:

		SceneBackground_STATE mBackgroundState;
		Geometry_STATE mGeoState;
		Material_STATE mMatState;
		DirectionLight_STATE mDirLightState;
		AmbientLight_STATE mAmbientState;

	private:
		
		/*SceneInfo::Ptr mSceneInfo{ nullptr };
		RendererInfo::Ptr mRenderInfo{ nullptr };
		CameraInfo::Ptr mMainCamera{ nullptr };*/

		std::unordered_map <u32, std::vector<ModelInfo>> mModelMap;
		
	};
}