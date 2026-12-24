#pragma once
#include "../../../global/base.h"
#include "../shaderChunk/shaderChunk.h"

namespace ff {

	namespace meshScreenSpace {
		// 顶点 position.xy 即为 NDC，不使用 modelView / projection / model 矩阵
		static const std::string vertex =
			common +
			positionParseVertex +
			uvParseVertex +
			"void main() {\n" +
			uvVertex +
			"	gl_Position = vec4(position.x, position.y, 0.0, 1.0);\n"
			"}\n";

		static const std::string fragment =
			common +
			uvParseFragment +
			diffuseMapParseFragment +
			"out vec4 fragmentColor;\n"
			"uniform float opacity;\n"
			"void main() {\n"
			"	vec4 diffuseColor = vec4(vec3(1.0), opacity);\n" +
			diffuseMapFragment +
			"	fragmentColor = vec4(linearToSrgb(diffuseColor.rgb), diffuseColor.a);\n"
			"}\n";
	}
}
