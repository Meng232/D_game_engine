#pragma once
#include "../../../global/base.h"

namespace ff {

	static const std::string specularMapFragment =
		"float specularStrength = 0.35;\n"\
		"#ifdef USE_SPECULARMAP\n"\
		"	specularStrength = texture2D(specularMap, fragUV).r;\n"\
		"#endif\n"\
		"\n";
}