#include "mousePickMaterial.h"


namespace ff {
	MousePickMaterial::MousePickMaterial() noexcept
	{
		mType = MaterialName::MousePickMaterial;
		mIsMousePickMaterial = true;
		mDrawMode = DrawMode::Triangles;
	}
	MousePickMaterial::~MousePickMaterial() noexcept
	{
	}
}