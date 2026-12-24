#pragma once
#include "material.h"

namespace ff {

	class DepthMaterial :public Material {
	public:

		//类行存在于自己内部,不是直接用一个枚举,我感觉这样比枚举强一百倍

		static constexpr uint32_t	NoPacking = 0;
		static constexpr uint32_t	RGBADepthPacking = 1;

		using Ptr = std::shared_ptr<DepthMaterial>;
		static Ptr create(uint32_t packing = NoPacking) { return std::make_shared<DepthMaterial>(packing); }

		DepthMaterial(uint32_t packing) noexcept;

		~DepthMaterial() noexcept;

	public:
		//是否启用深度打包
		uint32_t mPacking{ NoPacking };
	};
}