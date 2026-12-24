#pragma once
#include "material.h"

namespace ff {

	class CubeMaterial :public Material {
	public:
		using Ptr = std::shared_ptr<CubeMaterial>;
		static Ptr create() { return std::make_shared<CubeMaterial>(); }

		CubeMaterial() noexcept;

		~CubeMaterial() noexcept;
	};

	class SphereCubeMaterial : public Material {
	public:
		using Ptr = std::shared_ptr<SphereCubeMaterial>;
		static Ptr create() { return std::make_shared<SphereCubeMaterial>(); }

		SphereCubeMaterial() noexcept;

		~SphereCubeMaterial() noexcept;
	};
}