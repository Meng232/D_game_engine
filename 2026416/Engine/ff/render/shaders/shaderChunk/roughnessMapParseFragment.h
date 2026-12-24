#pragma once
#include "../../../global/base.h"

namespace ff {
	static const std::string roughnessMapParseFragment =
		"#ifdef HAS_ROUGHNESS_MAP\n"\
		"	uniform sampler2D roughnessMap;\n"\
		"#endif\n"\
		"\n";
}
