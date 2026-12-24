#pragma once
#include "../../../global/base.h"

namespace ff {
	// 仅方向光 GGX，无 IBL 多重采样；间接项在 meshPbr 主流程里用环境光近似。
	static const std::string lightsPbrParseFragment =
		"\n"\
		"struct PbrMaterial {\n"\
		"	vec3 albedo;\n"\
		"	float roughness;\n"\
		"};\n"\
		"\n"\
		"float distributionGGX(float NdotH, float roughness) {\n"\
		"	float a = roughness * roughness;\n"\
		"	float a2 = a * a;\n"\
		"	float denom = NdotH * NdotH * (a2 - 1.0) + 1.0;\n"\
		"	return a2 / max(PI * denom * denom, 1e-6);\n"\
		"}\n"\
		"\n"\
		"float geometrySchlickGGX(float NdotX, float roughness) {\n"\
		"	float r = roughness + 1.0;\n"\
		"	float k = (r * r) / 8.0;\n"\
		"	return NdotX / max(NdotX * (1.0 - k) + k, 1e-6);\n"\
		"}\n"\
		"\n"\
		"float geometrySmith(float NdotV, float NdotL, float roughness) {\n"\
		"	return geometrySchlickGGX(NdotV, roughness) * geometrySchlickGGX(NdotL, roughness);\n"\
		"}\n"\
		"\n"\
		"vec3 fresnelSchlick(float cosTheta, vec3 F0) {\n"\
		"	return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);\n"\
		"}\n"\
		"\n"\
		"void RE_Direct_PBR(const in IncidentLight directLight, const in GeometricContext geometry, const in PbrMaterial mat, inout ReflectedLight reflectedLight) {\n"\
		"	vec3 N = normalize(geometry.normal);\n"\
		"	vec3 V = normalize(-geometry.viewDir);\n"\
		"	vec3 L = normalize(-directLight.direction);\n"\
		"	vec3 H = normalize(L + V);\n"\
		"	float NdotL = saturate(dot(N, L));\n"\
		"	float NdotV = saturate(dot(N, V));\n"\
		"	float NdotH = saturate(dot(N, H));\n"\
		"	float HdotV = saturate(dot(H, V));\n"\
		"	if (NdotL <= 0.0 || NdotV <= 0.0) return;\n"\
		"	vec3 F0 = vec3(0.04);\n"\
		"	float D = distributionGGX(NdotH, mat.roughness);\n"\
		"	float G = geometrySmith(NdotV, NdotL, mat.roughness);\n"\
		"	vec3 F = fresnelSchlick(HdotV, F0);\n"\
		"	vec3 specular = (D * G * F) / max(4.0 * NdotV * NdotL, 1e-6);\n"\
		"	vec3 kS = F;\n"\
		"	vec3 kD = (vec3(1.0) - kS);\n"\
		"	reflectedLight.directDiffuse += kD * mat.albedo * (1.0 / PI) * directLight.color * NdotL;\n"\
		"	reflectedLight.directSpecular += specular * directLight.color * NdotL;\n"\
		"}\n"\
		"\n"\
		"#define RE_Direct	RE_Direct_PBR\n"\
		"\n";
}
