#pragma once 
#include "../../../global/base.h"
#include "../shaderChunk/shaderChunk.h"

namespace ff {

	namespace mousePick {
		static const std::string vertex =
			positionParseVertex +
			uniformMatricesVertex +
			"void main() {\n" +
			beginVertex +
			projectVertex +
			"}\n";

		static const std::string fragment =
			"out vec4 fragmentColor;\n"\
			"uniform vec3 colorMousePick;\n"\
			"void main() {\n" \
			"	fragmentColor = vec4(colorMousePick,1.0);\n"\
			"}\n";
	}

	namespace shaderMaterial {
		static const std::string vertex = "";

		static const std::string fragment = "";
	}
}