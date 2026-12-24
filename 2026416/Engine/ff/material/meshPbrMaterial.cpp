#include "meshPbrMaterial.h"

namespace ff {

	MeshPbrMaterial::MeshPbrMaterial() noexcept {
		mType = MaterialName::MeshPbrMaterial;
		mIsMeshPbrMaterial = true;
		mDrawMode = DrawMode::Triangles;
	}

	MeshPbrMaterial::~MeshPbrMaterial() noexcept = default;
}
