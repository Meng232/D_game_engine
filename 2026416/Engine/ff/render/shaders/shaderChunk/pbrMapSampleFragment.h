#pragma once
#include "../../../global/base.h"

namespace ff {
	// 无金属度：仅粗糙度；glTF ORM 贴图 G=粗糙，无 G 时用 R（灰度粗糙贴图）。
	static const std::string pbrMapSampleFragment =
		"float roughnessTex = 1.0;\n"\
		"#ifdef HAS_ROUGHNESS_MAP\n"\
		"	vec4 _tr = texture2D(roughnessMap, fragUV);\n"\
		"	roughnessTex = (_tr.g > 0.001) ? _tr.g : _tr.r;\n"\
		"#endif\n"\
		"float roughnessV = clamp(roughness * roughnessTex, 0.04, 1.0);\n"\
		"\n";
}
