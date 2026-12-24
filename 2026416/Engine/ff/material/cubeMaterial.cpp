#include "cubeMaterial.h"

namespace ff {

	CubeMaterial::CubeMaterial() noexcept {
		mType = MaterialName::CubeMaterial;
		mIsCubeMaterial = true;
		mDrawMode = DrawMode::Triangles;
	}

	CubeMaterial::~CubeMaterial() noexcept {}

	SphereCubeMaterial::SphereCubeMaterial() noexcept {
		mType = MaterialName::SphereCubeMaterial;
		mIsSphereCubeMaterial = true;
		mDrawMode = DrawMode::Triangles;
	}

	SphereCubeMaterial::~SphereCubeMaterial() noexcept {}
}