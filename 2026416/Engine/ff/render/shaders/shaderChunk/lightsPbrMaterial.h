#pragma once
#include "../../../global/base.h"

namespace ff {
	static const std::string lightsPbrMaterial =
		"PbrMaterial material;\n"\
		"material.albedo = diffuseColor.rgb;\n"\
		"material.roughness = roughnessV;\n"\
		"\n";
}
