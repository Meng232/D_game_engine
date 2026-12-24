#pragma once
#include "../../../global/base.h"

namespace ff {
	static const std::string diffuseMapFragment =
		"#ifdef HAS_DIFFUSE_MAP\n"\
		"\tdiffuseColor.rgb = srgbToLinear(texture(diffuseMap, fragUV).rgb);\n"\
		"\t// multiply alpha by texture alpha so texture transparency is respected\n"\
		"\tfloat texAlpha = texture(diffuseMap, fragUV).a;\n"\
		"\t// if diffuseColor.a was set from material.opacity, multiply it by texture alpha\n"\
		"\tdiffuseColor.a *= texAlpha;\n"\
		"#endif\n"\
		"\n";
}