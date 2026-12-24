#pragma once
#include "material.h"

namespace ff {

	class MousePickMaterial :public Material {
	public:

		using Ptr = std::shared_ptr<MousePickMaterial>;
		static Ptr create() { return std::make_shared<MousePickMaterial>(); }

		MousePickMaterial() noexcept;

		~MousePickMaterial() noexcept;
	};
}