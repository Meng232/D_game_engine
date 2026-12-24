#include "meshScreenSpaceMaterial.h"

namespace ff {

	MeshScreenSpaceMaterial::MeshScreenSpaceMaterial() noexcept {
		mType = MaterialName::MeshScreenSpaceMaterial;
		mIsMeshScreenSpaceMaterial = true;
		mDrawMode = DrawMode::Triangles;
	}

	MeshScreenSpaceMaterial::~MeshScreenSpaceMaterial() noexcept {}
}
