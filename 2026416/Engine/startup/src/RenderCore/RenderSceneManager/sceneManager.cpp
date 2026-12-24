#include "sceneManager.h"
#include "rcUniformAdapter.h"
#include "../renderCore.h"
#include "../../ff/render/driver/driverMaterials.h"
#include "../../ff/loader/cubeTextureLoader.h"
#include "../../ff/loader/textureLoader.h"
#include "../../ff/geometries/planeGeometry.h"
#include "../../ff/material/meshBasicMaterial.h"
#include "../../ff/material/meshPhongMaterial.h"
#include "../../ff/material/meshPbrMaterial.h"
#include "../../ff/material/ShaderMaterial.h"
#include "../../ff/animation/animationAction.h"
#include "../../globalAllocation/levelBase/mixin/timerMixin.hpp"

#include <cmath>
#include <string>

namespace RC {

	ff::Geometry::Ptr SceneManager::createGeo() 
	{ 
		if (!mGeoState.isOpen) {
			ff::PlaneGeometry::Ptr geo = ff::PlaneGeometry::create(1.0f,1.0f,1.0f,1.0f);
			return geo;
		}

		ff::Geometry::Ptr geo = ff::Geometry::create();
		for (auto& iter : mGeoState.vbos) 
		{
			if (std::holds_alternative<Geometry_STATE::GeoVbo<f32>>(iter)) {

				auto& vboV = std::get<Geometry_STATE::GeoVbo<f32>>(iter);

				geo->setAttribute(vboV.name, ff::Attributef::create(vboV.data, vboV.size, ff::BufferAllocType::StaticDrawBuffer));
			}
			else if (std::holds_alternative<Geometry_STATE::GeoVbo<u32>>(iter)) {

				auto& vboV = std::get<Geometry_STATE::GeoVbo<u32>>(iter);

				//geo->setAttribute(vboV.name, ff::Attributef::create(vboV.data, vboV.size, ff::BufferAllocType::StaticDrawBuffer));
			}

		}
		if (!mGeoState.ebo.empty()) 
		{
			geo->setIndex( ff::Attributei::create(mGeoState.ebo, 1) );
		}
		return geo;
	}

	ff::Material::Ptr SceneManager::createMaterial()
	{
		if (!mMatState.isOpen) {
			ff::Material::Ptr mat = ff::MeshBasicMaterial::create();
			mat->mDiffuseMap = ff::TextureLoader::load("assets/textures/defaultTexture.jpg");
			return mat;
		}

		if (mMatState.type == MaterialType::Custom
			&& !mMatState.shaderVertPath.empty()
			&& !mMatState.shaderFragPath.empty()) {
			auto smat = ff::ShaderMaterial::create(mMatState.shaderVertPath, mMatState.shaderFragPath);
			fillUniformHandleMapFromRC(mMatState.Unifroms, smat->mUniforms);
			// 与 Phong 一致：让 DriverProgram 能注入 HAS_DIFFUSE_MAP / USE_NORMALMAP 等宏（getParameters 读 mDiffuseMap）
			for (auto& [_n, _v] : mMatState.Unifroms) {
				if (!std::holds_alternative<MaterialInfo>(_n))
					continue;
				MaterialInfo name = std::get<MaterialInfo>(_n);
				if (name == MaterialInfo::DiffuseMap) {
					if (std::holds_alternative<std::string>(_v))
						smat->mDiffuseMap = ff::TextureLoader::load(std::get<std::string>(_v));
					else if (std::holds_alternative<Core::TextureInfo::Ptr>(_v)) {
						auto tip = std::get<Core::TextureInfo::Ptr>(_v);
						if (tip)
							smat->mDiffuseMap = tip->getTexture();
					}
				}
				else if (name == MaterialInfo::NormulMap) {
					if (std::holds_alternative<std::string>(_v))
						smat->mNormalMap = ff::TextureLoader::load(std::get<std::string>(_v));
					else if (std::holds_alternative<Core::TextureInfo::Ptr>(_v)) {
						auto tip = std::get<Core::TextureInfo::Ptr>(_v);
						if (tip)
							smat->mNormalMap = tip->getTexture();
					}
				}
			}
			return std::static_pointer_cast<ff::Material>(smat);
		}

		ff::Material::Ptr mat;
		if (mMatState.type == MaterialType::Phong)
			mat = ff::MeshPhongMaterial::create();
		else if (mMatState.type == MaterialType::PBR)
			mat = ff::MeshPbrMaterial::create();
		else if (mMatState.type == MaterialType::Basic)
			mat = ff::MeshBasicMaterial::create();
		if (!mat)
			mat = ff::MeshBasicMaterial::create();

		if (!mMatState.Unifroms.empty()) {
			for (auto& [_n, _v] : mMatState.Unifroms) {
				if (std::holds_alternative<MaterialInfo>(_n)) {
					MaterialInfo name = std::get<MaterialInfo>(_n);
					if (name == MaterialInfo::DiffuseMap) {
						if (std::holds_alternative<std::string>(_v))
							mat->mDiffuseMap = ff::TextureLoader::load(std::get<std::string>(_v));
						else if (std::holds_alternative<Core::TextureInfo::Ptr>(_v)) {
							auto tip = std::get<Core::TextureInfo::Ptr>(_v);
							if (tip)
								mat->mDiffuseMap = tip->getTexture();
						}
					}
					else if (name == MaterialInfo::NormulMap) {
						if (std::holds_alternative<std::string>(_v))
							mat->mNormalMap = ff::TextureLoader::load(std::get<std::string>(_v));
						else if (std::holds_alternative<Core::TextureInfo::Ptr>(_v)) {
							auto tip = std::get<Core::TextureInfo::Ptr>(_v);
							if (tip)
								mat->mNormalMap = tip->getTexture();
						}
					}
					// 未实现的 MaterialInfo 或 value 类型不匹配时跳过
				}
				else if (std::holds_alternative<std::string>(_n)) {
					// 自定义 uniform：标准材质管线由 ShaderLib 决定，此处不写 ff 侧 map
				}
			}
		}
		return mat;
	}

	bool SceneManager::clearState()
	{

		mGeoState = Geometry_STATE{};
		mMatState = Material_STATE{}; 
		mDirLightState = DirectionLight_STATE{};
		mAmbientState = AmbientLight_STATE{};
		mBackgroundState = SceneBackground_STATE{};
		return true;
	}

	bool SceneManager::createObject(u32 id, std::optional<Core::SceneInfo::Ptr> sceneOverride)
	{
		Core::SceneInfo::Ptr sceneInfo = sceneOverride.value_or(mScene);
		auto& pool = mGroupPool;
		if (!sceneInfo) return false;
		if (!sceneInfo->scene) {
			sceneInfo->scene = ff::Scene::create();
			if (!sceneInfo->scene) return false;
		}

		if (!mRenderer || !mRenderer->render) {
			return false;
		}

		auto& groupInfo = pool[id];
		if (!groupInfo.group) {
			groupInfo.group = ff::Group::create();
			sceneInfo->scene->addChild(groupInfo.group);
		}
		else if (groupInfo.group->getParent() != sceneInfo->scene) {
			groupInfo.group->removeFromParent();
			sceneInfo->scene->addChild(groupInfo.group);
		}

		auto geo = createGeo();
		auto mat = createMaterial();
		if (!geo || !mat) return false;

		auto mesh = ff::Mesh::create(geo, mat);
		if (!mesh) return false;

		groupInfo.group->addChild(mesh);

		ModelInfo info;
		info.model = mesh;
		info.animatons = {};
		mModelMap[id].push_back(info); 

		return true;
	}

	bool SceneManager::createDirctionLight(u32 id, std::optional<Core::SceneInfo::Ptr> sceneOverride)
	{
		Core::SceneInfo::Ptr sceneInfo = sceneOverride.value_or(mScene);
		auto& pool = mGroupPool;
		if (!sceneInfo) return false;
		if (!sceneInfo->scene) {
			sceneInfo->scene = ff::Scene::create();
			if (!sceneInfo->scene) return false;
		}

		auto& groupInfo = pool[id];
		if (!groupInfo.group) {
			groupInfo.group = ff::Group::create();
			sceneInfo->scene->addChild(groupInfo.group);
		}
		else if (groupInfo.group->getParent() != sceneInfo->scene) {
			groupInfo.group->removeFromParent();
			sceneInfo->scene->addChild(groupInfo.group);
		}

		ff::DirectionalLight::Ptr dirLight = nullptr;
		for (auto& child : groupInfo.group->getMChildren()) {
			if (child->mIsDirectionalLight) {
				dirLight = std::static_pointer_cast<ff::DirectionalLight>(child);
				break;
			}
		}

		if (!dirLight) {
			dirLight = ff::DirectionalLight::create();
			if (!dirLight) return false;
			groupInfo.group->addChild(dirLight);
		}

		dirLight->setPosition(mDirLightState.pos);
		dirLight->mColor = mDirLightState.color;
		dirLight->mIntensity = mDirLightState.instanse;
		dirLight->mCastShadow = mDirLightState.isOpenShadowMap;
		dirLight->lookAt(mDirLightState.dir, glm::vec3(0.0f, 1.0f, 0.0f));
		return true;
	}

	bool SceneManager::createAmbientLight(u32 id, std::optional<Core::SceneInfo::Ptr> sceneOverride) {
		(void)sceneOverride;
		auto& pool = mGroupPool;
		ff::Group::Ptr gro;
		auto iter = pool.find(id);
		if (iter == pool.end()) 
		{
			gro = ff::Group::create();
			return true;
		}
		else 
		{
			gro = iter->second.group;
		}

		ff::AmbientLight::Ptr ligh = ff::AmbientLight::create();
		gro->addChild(ligh);
		return true;
	}

	bool SceneManager::readObject(std::string path, u32 id, std::optional<Core::SceneInfo::Ptr> sceneOverride) {
		return readObject(std::move(path), id, sceneOverride, false);
	}

	bool SceneManager::readObject(std::string path, u32 id, std::optional<Core::SceneInfo::Ptr> sceneOverride, bool useMaterialStateFromSceneManager) {
		Core::SceneInfo::Ptr sceneInfo = sceneOverride.value_or(mScene);
		auto& pool = mGroupPool;
		if (!sceneInfo) return false;
		if (!sceneInfo->scene) {
			sceneInfo->scene = ff::Scene::create();
			if (!sceneInfo->scene) return false;
		}

		ff::Material::Ptr materialOverride = nullptr;
		if (useMaterialStateFromSceneManager)
			materialOverride = createMaterial();

		ff::AssimpResult::Ptr assimpResult = ff::AssimpLoader::load(path, materialOverride);
		if (!assimpResult)
			return false;
		ModelInfo model;
		model.model = assimpResult -> mObject;
		model.animatons = assimpResult -> mActions;

		ff::Group::Ptr gro;
		auto iter = pool.find(id);
		if(iter == pool.end())
		{
			gro = ff::Group::create();
			GroupInfo info;
			info.group = gro;
			pool.emplace(id, info);
			sceneInfo->scene->addChild(gro);
		}
		else {
			gro = iter->second.group;
			auto targetScene = sceneInfo->scene;
			bool moved = (gro->getParent() != targetScene);
			if (moved) {
				gro->removeFromParent();
				sceneInfo->scene->addChild(gro);
			}
		}

		gro->addChild(model.model);
		mModelMap[id].push_back(model);
		return true;
	}

	bool SceneManager::create2DPlaneWithTexture(const std::string& texPath, u32 id, f32 x, f32 y, f32 z, f32 width, f32 height, std::optional<Core::SceneInfo::Ptr> sceneOverride, bool transparent) {
		Core::SceneInfo::Ptr sceneInfo = sceneOverride.value_or(mScene);
		auto& pool = mGroupPool;
		if (!sceneInfo || !sceneInfo->scene)
			return false;
		if (width <= 0 || height <= 0)
			return false;

		ff::PlaneGeometry::Ptr geo = ff::PlaneGeometry::create(width, height, 1.0f, 1.0f);
		ff::Material::Ptr mat = ff::Material::create();
		mat->setType(ff::MaterialName::MeshBasicMaterial);
		mat->mIsMeshBasicMaterial = true;
		mat->mDrawMode = ff::DrawMode::Triangles;
		mat->mDiffuseMap = ff::TextureLoader::load(texPath);
		mat->mTransparent = transparent;
		mat->mOpacity = 1.0f;
		// 透明 2D：走 DefaultBlending（RGB/A 分离因子与 material.h 注释一致）；关深度写入避免叠到已清空的 depth 上整面不通过
		if (transparent) {
			mat->mBlendingType = ff::BlendingType::DefaultBlending;
			mat->mDepthWrite = false;
		}

		auto mesh = ff::Mesh::create(geo, mat);
		if (!mesh)
			return false;

		ff::Group::Ptr gro;
		auto iter = pool.find(id);
		if (iter == pool.end()) {
			gro = ff::Group::create();
			GroupInfo info;
			info.group = gro;
			pool.emplace(id, info);
			sceneInfo->scene->addChild(gro);
		} else {
			gro = iter->second.group;
			auto targetScene = sceneInfo->scene;
			bool moved = (gro->getParent() != targetScene);
			if (moved) {
				gro->removeFromParent();
				sceneInfo->scene->addChild(gro);
			}
		}

		gro->addChild(mesh);
		setObjectPosition(x, y, z, id);
		setScale(1.0f, 1.0f, 1.0f, id);

		ModelInfo model;
		model.model = mesh;
		model.animatons = {};
		mModelMap[id].push_back(model);
		return true;
	}

	void SceneManager::ensureEmptyGroup(u32 id, std::optional<Core::SceneInfo::Ptr> sceneOverride) {
		auto& pool = mGroupPool;
		Core::SceneInfo::Ptr sceneInfo = sceneOverride.value_or(mScene);
		if (!sceneInfo || !sceneInfo->scene) return;
		auto& groupInfo = pool[id];
		if (!groupInfo.group) {
			groupInfo.group = ff::Group::create();
			sceneInfo->scene->addChild(groupInfo.group);
		}
		else if (groupInfo.group->getParent() != sceneInfo->scene) {
			groupInfo.group->removeFromParent();
			sceneInfo->scene->addChild(groupInfo.group);
		}
	}

	bool SceneManager::processBackground()
	{
		if (mBackgroundState.mNeedUpdate == true) {
            mScene->scene->mNeedUpdateBackground = true;

			if (mBackgroundState.path.size() == 6) {

				auto cubeTex = ff::CubeTextureLoader::load(mBackgroundState.path);
				mScene->scene->mBackground = cubeTex;
			}
			else if (mBackgroundState.path.size() == 1){
				auto tex = ff::TextureLoader::load(mBackgroundState.path[0]);
				mScene->scene->mBackground = tex;
				
				//std::cout << "鎴愬姛閰嶇疆鑳屾櫙" << std::endl;
				if (std::holds_alternative <std::monostate>(mScene->scene->mBackground)) {
					assert(((void)"error in processBackground", false));
				}
			}
			else {
				assert(((void)"background size error in sceneManager of provessBackground", false));
			}
		}
		return true;
	}

	void SceneManager::setObjectPosition(f32 x, f32 y, f32 z, u32 id) {
		auto it = mGroupPool.find(id);
		if (it != mGroupPool.end()) it->second.setPosition(x, y, z);
	}

	void SceneManager::setObjectRotate(f32 x, f32 y, f32 z, u32 id) {
		auto it = mGroupPool.find(id);
		if (it != mGroupPool.end()) it->second.setRotate(x, y, z);
	}

	void SceneManager::setScale(f32 x, f32 y, f32 z, u32 id) {
		auto it = mGroupPool.find(id);
		if (it != mGroupPool.end()) it->second.setScale(x, y, z);
	}

	bool SceneManager::hasAnimations(u32 entityId) const {
		auto it = mModelMap.find(entityId);
		if (it == mModelMap.end() || it->second.empty()) return false;
		for (const auto& mi : it->second) {
			if (!mi.animatons.empty()) return true;
		}
		return false;
	}

	u32 SceneManager::getFirstModelAnimationClipCount(u32 entityId) const noexcept {
		auto it = mModelMap.find(entityId);
		if (it == mModelMap.end() || it->second.empty())
			return 0u;
		for (const auto& mi : it->second) {
			if (!mi.animatons.empty())
				return static_cast<u32>(mi.animatons.size());
		}
		return 0u;
	}

	void SceneManager::registerActiveAnimation(u32 entityId, u32 clipIndex, const std::string& clipName, float crossfadeDuration) {
		auto it = mModelMap.find(entityId);
		if (it == mModelMap.end() || it->second.empty()) return;
		u32 resolvedIdx = clipIndex;
		ff::AnimationAction::Ptr action;
		for (const auto& mi : it->second) {
			if (!mi.animatons.empty()) {
				if (!clipName.empty()) {
					for (u32 i = 0; i < (u32)mi.animatons.size(); ++i) {
						if (mi.animatons[i] && mi.animatons[i]->mName == clipName) {
							resolvedIdx = i;
							action = mi.animatons[i];
							break;
						}
					}
				}
				if (!action && resolvedIdx < (u32)mi.animatons.size()) {
					action = mi.animatons[resolvedIdx];
				}
				break;
			}
		}
		if (!action) return;

		ff::AnimationAction::Ptr prevAction;
		auto prevIt = mActiveAnimations.find(entityId);
		if (prevIt != mActiveAnimations.end() && prevIt->second.action && prevIt->second.action != action)
			prevAction = prevIt->second.action;

		action->setMixDurationSeconds(crossfadeDuration);
		if (prevAction) {
			prevAction->clearAccidentAnimation();
			prevAction->mRunning = true;
			action->setAccidentAnimation(prevAction);
		}
		action->play(true);
		mActiveAnimations[entityId] = { entityId, resolvedIdx, clipName, action, 0.0f, crossfadeDuration };
	}

	void SceneManager::unregisterActiveAnimations(const std::vector<u32>& entityIds) {
		for (u32 id : entityIds) {
			if (mActiveAnimations.find(id) != mActiveAnimations.end())
				mActiveAnimations.erase(id);
		}
	}

	std::vector<u32> SceneManager::getActiveAnimationEntityIds() const {
		std::vector<u32> out;
		out.reserve(mActiveAnimations.size());
		for (const auto& [id, _] : mActiveAnimations) out.push_back(id);
		return out;
	}

	void SceneManager::setActiveAnimationPlaybackSpeed(u32 entityId, float playbackSpeed) noexcept {
		auto it = mActiveAnimations.find(entityId);
		if (it == mActiveAnimations.end() || !it->second.action)
			return;
		if (!std::isfinite(playbackSpeed) || playbackSpeed <= 0.0f)
			it->second.action->mSpeed = 1.0f;
		else
			it->second.action->mSpeed = playbackSpeed;
	}

	void SceneManager::syncAnimationData(u32 entityId, float time, u32 clipIndex, const std::string& clipName, float crossfadeDuration) {
		auto it = mActiveAnimations.find(entityId);
		if (it == mActiveAnimations.end()) return;
		auto& e = it->second;
		bool clipChanged = (clipIndex != e.clipIndex || clipName != e.clipName);
		e.time = time;
		e.clipIndex = clipIndex;
		e.clipName = clipName;
		e.crossfadeDuration = crossfadeDuration;
		if (clipChanged) {
			registerActiveAnimation(entityId, clipIndex, clipName, crossfadeDuration);
			it = mActiveAnimations.find(entityId);
			if (it != mActiveAnimations.end()) it->second.time = time;
		}
		{
			auto itMix = mActiveAnimations.find(entityId);
			if (itMix != mActiveAnimations.end())
				itMix->second.action->setMixDurationSeconds(crossfadeDuration);
		}
	}

	void SceneManager::update() {
		float dt = static_cast<float>(TimerManager::getInstance()->getLastFrameTime());
		for (auto& [id, entry] : mActiveAnimations) {
			entry.action->update(dt);
		}
	}
}