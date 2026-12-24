#include "ShaderMaterial.h"

namespace ff {

	ShaderMaterial::ShaderMaterial(std::string _vp, std::string _fp) noexcept {

		mType = MaterialName::ShaderMaterial;
		mIsShaderMaterial = true;
		mDrawMode = DrawMode::Triangles;

		mVertexShaderPath = _vp;
		mFragmentShaderPath = _fp;
	}

	ShaderMaterial::~ShaderMaterial() noexcept {}

	void ShaderMaterial::setShaderUniforms(std::string name,std::any uniform)
	{

		//这里不好检擦,放弃检查

		mUniforms[name].mValue = uniform;
		mUniforms[name].mNeedsUpdate = true;
	}

}