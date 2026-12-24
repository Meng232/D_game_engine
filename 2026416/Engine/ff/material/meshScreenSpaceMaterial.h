#pragma once
#include "material.h"

namespace ff {

	class MeshScreenSpaceMaterial : public Material {
	public:
		using Ptr = std::shared_ptr<MeshScreenSpaceMaterial>;
		static Ptr create() { return std::make_shared<MeshScreenSpaceMaterial>(); }

		MeshScreenSpaceMaterial() noexcept;

		~MeshScreenSpaceMaterial() noexcept;
	};
}
