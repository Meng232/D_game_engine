#pragma once
#include "material.h"
#include "../render/shaders/uniformsLib.h"
#include <any>

/*
* 2026年3月28日更新,比赛前最后一搏,自定义Material的实现
*/
namespace ff {

	class ShaderMaterial :public Material {
	public:
		using Ptr = std::shared_ptr<ShaderMaterial>;
		static Ptr create(std::string vertexPath, std::string fragmentPath) {
			return std::make_shared<ShaderMaterial>(std::move(vertexPath), std::move(fragmentPath));
		}

		ShaderMaterial(std::string _vp , std::string _fp) noexcept;

		~ShaderMaterial() noexcept;
		
		void setShaderUniforms(std::string name,std::any uniform);

	public:

		std::string mVertexShaderPath;
		std::string mFragmentShaderPath;

		UniformHandleMap mUniforms; //自定义的unifrom
	};
}