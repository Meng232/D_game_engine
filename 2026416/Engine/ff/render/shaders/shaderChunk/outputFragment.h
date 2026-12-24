#pragma once
#include "../../../global/base.h"

namespace ff {

	static const std::string outputFragment =
		"fragmentColor = vec4(linearToSrgb(outgoingLight), diffuseColor.a);\n"\
		"\n";
}