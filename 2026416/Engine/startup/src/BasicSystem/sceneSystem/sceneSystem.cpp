#include "../../component/sceneSystem.h"
#include "../../RenderCore/renderCore.h"
#include "../../RenderCore/RenderVirtualSceneManager/virtualSceneManager.h"
#include "../../component/basisComponent.h"
#include "../../UI/overlayPlane2D.hpp"
#include <optional>
#include <string>
#include <variant>

namespace RC {

	namespace {

	void applyEntityMaterialToMatState(gg::Querier* q, gg::EntityID entity, SceneManager* sm) {
		sm->mMatState.isOpen = true;
		sm->mMatState.shaderVertPath.clear();
		sm->mMatState.shaderFragPath.clear();

		if (q->isHasComponent<RC::Material>(entity)) {
			auto* mat = q->getComponent<RC::Material>(entity);
			sm->mMatState.type = mat->mType;
			if (!mat->uniforms.uniforms.empty())
				sm->mMatState.Unifroms = mat->uniforms.uniforms;
			if (mat->mType == MaterialType::Custom) {
				sm->mMatState.shaderVertPath = mat->vertShader;
				sm->mMatState.shaderFragPath = mat->fragShader;
			}
		} else if (q->isHasComponent<RC::ShaderMaterial>(entity))
			sm->mMatState.type = MaterialType::Custom;
		else
			sm->mMatState.type = MaterialType::Basic;

		if (q->isHasComponent<RC::ShaderMaterial>(entity)) {
			auto* sh = q->getComponent<RC::ShaderMaterial>(entity);
			if (sm->mMatState.shaderVertPath.empty())
				sm->mMatState.shaderVertPath = sh->vertShader;
			if (sm->mMatState.shaderFragPath.empty())
				sm->mMatState.shaderFragPath = sh->fragShader;
		}

		if (sm->mMatState.Unifroms.empty() && q->isHasComponent<Uniforms>(entity))
			sm->mMatState.Unifroms = q->getComponent<Uniforms>(entity)->uniforms;
	}

	} // namespace

	static Core::SceneInfo::Ptr resolveSceneFromDest(const RenderDest& dest) {
		if (std::holds_alternative<std::monostate>(dest)) return Core::mScene;
		if (std::holds_alternative<u32>(dest)) {
			auto om = RenderCore::getInstance()->getMeshOverlayManager();
			if (!om) return nullptr;
			auto* layer = om->getLayer(std::get<u32>(dest));
			return layer ? layer->scene : nullptr;
		}
		if (std::holds_alternative<std::string>(dest)) {
			auto vsMgr = RenderCore::getInstance()->getVirtualSceneManager();
			return vsMgr ? vsMgr->getScene(std::get<std::string>(dest)) : nullptr;
		}
		return nullptr;
	}

	static void processMesh(gg::Querier* q, gg::Commands& cmd, gg::EntityID entity,
		std::shared_ptr<SceneManager> sm, std::optional<Core::SceneInfo::Ptr> sceneOverride) {
		sm->clearState();

		if (q->isHasComponent<RC::MeshPath>(entity)) {
			auto com = q->getComponent<RC::MeshPath>(entity);
			if (!RC::tryProcessMeshPathAs2DOverlay(q, entity, com->path, sceneOverride)) {
				const bool useOverride = com->useSceneMaterial
					|| q->isHasComponent<RC::Material>(entity)
					|| q->isHasComponent<RC::ShaderMaterial>(entity);
				if (useOverride)
					applyEntityMaterialToMatState(q, entity, sm.get());
				sm->readObject(com->path, entity, sceneOverride, useOverride);
			}
		}
		else if (q->isHasComponent<RC::Vbo>(entity)) {
			auto com = q->getComponent<RC::Vbo>(entity);
			sm->mGeoState.isOpen = true;
			for (auto& it : com->vbos) {
				if (std::holds_alternative<RC::VboInfo<f32>>(it)) {
					auto& iter = std::get<RC::VboInfo<f32>>(it);
					SceneManager::Geometry_STATE::GeoVbo<f32> vbo;
					vbo.name = iter.name; vbo.size = iter.size; vbo.data = iter.vbo;
					sm->mGeoState.vbos.push_back(vbo);
				}
				else if (std::holds_alternative<RC::VboInfo<u32>>(it)) {
					auto& iter = std::get<RC::VboInfo<u32>>(it);
					SceneManager::Geometry_STATE::GeoVbo<u32> vbo;
					vbo.name = iter.name; vbo.size = iter.size; vbo.data = iter.vbo;
					if (vbo.name == "index" || vbo.name == "ebo") sm->mGeoState.ebo = vbo.data;
					else sm->mGeoState.vbos.push_back(vbo);
				}
			}
			applyEntityMaterialToMatState(q, entity, sm.get());
			sm->createObject(entity, sceneOverride);
		}
		else {
			sm->ensureEmptyGroup(entity, sceneOverride);
			return;
		}

		// 新建对象后立即同步 transform（因 transform 系统只处理 getChangeEntites，新建实体首帧会漏掉）
		if (q->isHasComponent<Position>(entity)) {
			auto* p = q->getComponent<Position>(entity);
			auto pos = p->getPosition();
			sm->setObjectPosition(pos[0], pos[1], pos[2], entity);
		}
		if (q->isHasComponent<Rotation>(entity)) {
			auto* r = q->getComponent<Rotation>(entity);
			auto rot = r->getRotation();
			sm->setObjectRotate(rot[0], rot[1], rot[2], entity);
		}
		if (q->isHasComponent<Scale>(entity)) {
			auto* s = q->getComponent<Scale>(entity);
			auto sc = s->getScale();
			sm->setScale(sc[0], sc[1], sc[2], entity);
		}

		if (q->isHasComponent<RC::MousePick>(entity))
			RenderCore::getInstance()->getInputManager()->registerPickEntity(entity);
	}

	void syncSceneMeshForEntityNow(gg::WorldAdmin& adm, gg::EntityID entity) {
		auto sm = RenderCore::getInstance()->getSceneManager();
		auto q = adm.querier;
		if (!q)
			return;
		if (!q->isHasComponent<RC::RenderObject>(entity))
			return;
		auto* ro = q->getComponent<RC::RenderObject>(entity);
		auto sceneInfo = resolveSceneFromDest(ro->mDest);
		auto sceneOverride = sceneInfo ? std::optional<Core::SceneInfo::Ptr>(sceneInfo) : std::nullopt;
		gg::Commands scratch(adm);
		processMesh(q, scratch, entity, sm, sceneOverride);
	}

	void basicProcessScene(gg::Commands& cmd, gg::WorldAdmin& adm) {
		auto sm = RenderCore::getInstance()->getSceneManager();
		auto q = adm.querier;
		auto entities = cmd.getChangeEntites<RC::RenderObject>();
		for (const auto& entity : entities) {
			if (!q->isHasComponent<RC::RenderObject>(entity)) continue;
			auto* ro = q->getComponent<RC::RenderObject>(entity);
			auto sceneInfo = resolveSceneFromDest(ro->mDest);
			auto sceneOverride = sceneInfo ? std::optional<Core::SceneInfo::Ptr>(sceneInfo) : std::nullopt;  // nullptr -> fallback mScene
			processMesh(q, cmd, entity, sm, sceneOverride);
		}
	}

	void basicCreateDirectionalLight(gg::Commands& cmd, gg::WorldAdmin& adm) {
		auto sceneManager = RenderCore::getInstance()->getSceneManager();
		auto querier = adm.querier;
		auto entities = cmd.getChangeEntites<RC::DirectionalLight>();

		for (const auto& entity : entities) {
			if (!querier->isHasComponent<RC::DirectionalLight>(entity)) continue;

			sceneManager->clearState();
			auto com = querier->getComponent<RC::DirectionalLight>(entity);

			sceneManager->mDirLightState.isOpen = true;
			sceneManager->mDirLightState.color = glm::vec3(com->color[0], com->color[1], com->color[2]);
			sceneManager->mDirLightState.dir = glm::vec3(com->dir[0], com->dir[1], com->dir[2]);
			sceneManager->mDirLightState.instanse = com->intensity;
			sceneManager->mDirLightState.isOpenShadowMap = com->shadowEnabled;

			if (querier->isHasComponent<Position>(entity)) {
				auto posCom = querier->getComponent<Position>(entity);
				auto p = posCom->getPosition();
				sceneManager->mDirLightState.pos = glm::vec3(p[0], p[1], p[2]);
			}

			auto sceneOverride = std::optional<Core::SceneInfo::Ptr>{};
			if (querier->isHasComponent<RC::RenderObject>(entity)) {
				auto* ro = querier->getComponent<RC::RenderObject>(entity);
				auto si = resolveSceneFromDest(ro->mDest);
				sceneOverride = si ? std::optional<Core::SceneInfo::Ptr>(si) : std::nullopt;
			}
			sceneManager->createDirctionLight(entity, sceneOverride);
		}
	}

}