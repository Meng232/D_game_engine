#pragma once
#include "../../../global/base.h"
#include "../shaderChunk/shaderChunk.h"
#include "../shaderChunk/roughnessMapParseFragment.h"
#include "../shaderChunk/pbrMapSampleFragment.h"
#include "../shaderChunk/lightsPbrParseFragment.h"
#include "../shaderChunk/lightsPbrMaterial.h"
#include "../shaderChunk/lightsPbrFragmentBegin.h"

namespace ff {

	namespace meshPbr {

		static const std::string vertex =
			"out vec3 viewPosition;\n" +
			common +
			positionParseVertex +
			normalParseVertex +
			colorParseVertex +
			uvParseVertex +
			uniformMatricesVertex +
			shadowMapParseVertex +
			skinningParseVertex +
			"void main() {\n" +
			beginNormal +
			skinBaseVertex +
			skinNormalVertex +
			normalDefaultVertex +
			normalVertex +
			beginVertex +
			skinningVertex +
			projectVertex +
			colorVertex +
			uvVertex +
			"	viewPosition = mvPosition.xyz;\n" +
			worldPositionVertex +
			shadowMapVertex +
			"}\n";

		static const std::string fragment =
			"in vec3 viewPosition;\n"
			"uniform float roughness;\n"
			"uniform float opacity;\n"
			"\n" +
			common +
			packing +
			normalParseFragment +
			roughnessMapParseFragment +
			normalMapParseFragment +
			colorParseFragment +
			uvParseFragment +
			diffuseMapParseFragment +
			lightsParseBegin +
			lightsPbrParseFragment +
			shadowMapParseFragment +
			"uniform mat4 modelViewMatrix;\n"
			"out vec4 fragmentColor;\n" +
			"void main() {\n"
			"vec4 diffuseColor = vec4(vec3(1.0), opacity);\n" +
			normalFragmentBegin +
			normalFragmentMap +
			diffuseMapFragment +
			colorFragment +
			pbrMapSampleFragment +
			"ReflectedLight reflectedLight = ReflectedLight(vec3(0.0), vec3(0.0), vec3(0.0), vec3(0.0));\n" +
			lightsPbrMaterial +
			lightsPbrFragmentBegin +
			"vec3 outgoingLight = reflectedLight.directDiffuse + reflectedLight.directSpecular + reflectedLight.indirectDiffuse + reflectedLight.indirectSpecular;\n" +
			outputFragment +
			"}\n";
	}
}
