#pragma once
#include "material.h"

namespace ff {

	class MeshPbrMaterial : public Material {
	public:
		using Ptr = std::shared_ptr<MeshPbrMaterial>;
		static Ptr create() { return std::make_shared<MeshPbrMaterial>(); }

		MeshPbrMaterial() noexcept;
		~MeshPbrMaterial() noexcept;

		float mRoughness{ 0.5f };
		Texture::Ptr mRoughnessMap{ nullptr };
	};
}
