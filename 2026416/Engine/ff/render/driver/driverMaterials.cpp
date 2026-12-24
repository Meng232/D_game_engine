#include "driverMaterials.h"
#include "driverMaterials.h"
#include "../../textures/texture.h"

namespace ff {

	DriverMaterial::DriverMaterial() noexcept {}

	DriverMaterial::~DriverMaterial() noexcept {}

	DriverMaterials::DriverMaterials(const DriverPrograms::Ptr& programs) noexcept {
		mPrograms = programs;
		EventDispatcher::getInstance()->addEventListener("materialDispose", this, &DriverMaterials::onMaterialDispose);
	}

	DriverMaterials::~DriverMaterials() noexcept {
		EventDispatcher::getInstance()->removeEventListener("materialDispose", this, &DriverMaterials::onMaterialDispose);
	}

	DriverMaterial::Ptr DriverMaterials::get(const Material::Ptr& material) noexcept {
		auto iter = mMaterials.find(material->getID());

		if (iter == mMaterials.end()) {
			iter = mMaterials.insert(std::make_pair(material->getID(), DriverMaterial::create())).first;
		}

		return iter->second;
	}

	void DriverMaterials::onMaterialDispose(const EventBase::Ptr& event) {
		auto material = (Material*)event->mTarget;

		//比如我们生成了一个material但是并没有使用，然后就析构了
		//在driverMaterials里面的mMaterials存储driverMaterial
		auto iter = mMaterials.find(material->getID());
		if (iter == mMaterials.end()) {
			return;
		}

		//内部的driverMaterial
		auto dMaterial = iter->second;

		//拿到当前material曾经使用过的所有DriverPrograms, 并且放弃掉对他们的引用计数
		auto programs = dMaterial->mPrograms;
		for (const auto& pIter : programs) {
			auto program = pIter.second;

			//program是DriverProgram
			//mPrograms是DriverPrograms
			mPrograms->release(program);
		}

		mMaterials.erase(iter);
	}

	void DriverMaterials::refreshMaterialUniforms(UniformHandleMap& uniformHandleMap, const Material::Ptr& material) {
		uniformHandleMap["opacity"].mValue = material->mOpacity;
		uniformHandleMap["opacity"].mNeedsUpdate = true;

		if (material->mIsMeshBasicMaterial) {
			auto basicMaterial = std::static_pointer_cast<MeshBasicMaterial>(material);
			refreshMaterialBasic(uniformHandleMap, basicMaterial);
		}

		if (material->mIsMeshScreenSpaceMaterial) {
			if ((material->mDiffuseMap && material->mDiffuseMap->mNeedsUpdate) || material->mNeedsUpdate) {
				uniformHandleMap["diffuseMap"].mValue = material->mDiffuseMap;
				uniformHandleMap["diffuseMap"].mNeedsUpdate = true;
			}
		}

		if (material->mIsMeshPhongMaterial) {
			auto phongMaterial = std::static_pointer_cast<MeshPhongMaterial>(material);
			refreshMaterialPhong(uniformHandleMap, phongMaterial);
		}

		if (material->mIsMeshPbrMaterial) {
			auto pbrMaterial = std::static_pointer_cast<MeshPbrMaterial>(material);
			refreshMaterialPbr(uniformHandleMap, pbrMaterial);
		}

		if (material->mIsCubeMaterial) {
			auto cubeMaterial = std::static_pointer_cast<CubeMaterial>(material);
			refreshMaterialCube(uniformHandleMap, cubeMaterial);
		}

		if (material->mIsSphereCubeMaterial) {
			auto sphereMaterial = std::static_pointer_cast<SphereCubeMaterial>(material);
			refreshMaterialSphereCube(uniformHandleMap, sphereMaterial);
		}
	}

	void DriverMaterials::refreshMaterialPbr(UniformHandleMap& uniformHandleMap, const MeshPbrMaterial::Ptr& material) {
		uniformHandleMap["roughness"].mValue = material->mRoughness;
		uniformHandleMap["roughness"].mNeedsUpdate = true;

		if ((material->mDiffuseMap && material->mDiffuseMap->mNeedsUpdate) || material->mNeedsUpdate) {
			uniformHandleMap["diffuseMap"].mValue = material->mDiffuseMap;
			uniformHandleMap["diffuseMap"].mNeedsUpdate = true;
		}

		if ((material->mNormalMap && material->mNormalMap->mNeedsUpdate) || material->mNeedsUpdate) {
			uniformHandleMap["normalMap"].mValue = material->mNormalMap;
			uniformHandleMap["normalMap"].mNeedsUpdate = true;
		}

		if ((material->mRoughnessMap && material->mRoughnessMap->mNeedsUpdate) || material->mNeedsUpdate) {
			uniformHandleMap["roughnessMap"].mValue = material->mRoughnessMap;
			uniformHandleMap["roughnessMap"].mNeedsUpdate = true;
		}
	}

	void DriverMaterials::refreshMaterialPhong(UniformHandleMap& uniformHandleMap, const MeshPhongMaterial::Ptr& material) {
		uniformHandleMap["shininess"].mValue = material->mShininess;
		uniformHandleMap["shininess"].mNeedsUpdate = true;

		if ((material->mDiffuseMap && material->mDiffuseMap->mNeedsUpdate) || material->mNeedsUpdate) {
			uniformHandleMap["diffuseMap"].mValue = material->mDiffuseMap;
			uniformHandleMap["diffuseMap"].mNeedsUpdate = true;
		}

		if ((material->mNormalMap && material->mNormalMap->mNeedsUpdate) || material->mNeedsUpdate) {
			uniformHandleMap["normalMap"].mValue = material->mNormalMap;
			uniformHandleMap["normalMap"].mNeedsUpdate = true;
		}

		if ((material->mSpecularMap && material->mSpecularMap->mNeedsUpdate) || material->mNeedsUpdate) {
			uniformHandleMap["specularMap"].mValue = material->mSpecularMap;
			uniformHandleMap["specularMap"].mNeedsUpdate = true;
		}
	}

	void DriverMaterials::refreshMaterialBasic(UniformHandleMap& uniformHandleMap, const MeshBasicMaterial::Ptr& material) {
		if ((material->mDiffuseMap && material->mDiffuseMap->mNeedsUpdate) || material->mNeedsUpdate) {
			uniformHandleMap["diffuseMap"].mValue = material->mDiffuseMap;
			uniformHandleMap["diffuseMap"].mNeedsUpdate = true;
		}
	}

	void DriverMaterials::refreshMaterialCube(UniformHandleMap& uniformHandleMap, const CubeMaterial::Ptr& material) {
		if ((material->mEnvMap && material->mEnvMap->mNeedsUpdate) || material->mNeedsUpdate) {
			uniformHandleMap["envMap"].mValue = material->mEnvMap;
			uniformHandleMap["envMap"].mNeedsUpdate = true;
		}
	}

	void DriverMaterials::refreshMaterialSphereCube(UniformHandleMap& uniformHandleMap, const SphereCubeMaterial::Ptr& material)
	{
		if ((material->mSphereEnvMap && material->mSphereEnvMap->mNeedsUpdate) || material->mNeedsUpdate) {
			uniformHandleMap["sphereCubeMap"].mValue = material->mSphereEnvMap;
			uniformHandleMap["sphereCubeMap"].mNeedsUpdate = true;
		}
	}

}