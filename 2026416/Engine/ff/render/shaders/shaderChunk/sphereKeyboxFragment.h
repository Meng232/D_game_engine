#pragma once
#include "../../../global/base.h"

namespace ff {

	static const std::string sphereCube =
		"#ifdef USE_SPHERECUBE\n"\
		"	uniform sampler2D sphereCubeMap;\n"\
		"#endif\n"\
		"\n";

	//计算球面天空盒的uvw
	static const std::string calculateSphereUvw =
		"#ifdef USE_SPHERECUBE\n"\
		"	vec2 uvwToUv(vec3 uvwN) {\n "\
		"	float phi = asin(uvwN.y);\n"\
		"	float theta = atan(uvwN.z, uvwN.x);\n"\
		"	float u = theta / (2.0 * PI) + 0.5;\n"\
		"	float v = phi / PI + 0.5;\n"\
		"	return vec2(u, v);\n"\
		"   }\n"\
		"#endif\n"\
		"\n";

	static const std::string finalSphereColor =
		"#ifdef USE_SPHERECUBE\n"\
		"   vec2 sphereUV = uvwToUv(normalize(uvw));\n"\
		"	vec4 envColor = texture(sphereCubeMap, sphereUV);\n"\
		"#endif\n"\
		"\n";

}