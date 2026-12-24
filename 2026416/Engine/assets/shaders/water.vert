#version 330 core

layout(location = POSITION_LOCATION) in vec3 position;
layout(location = NORMAL_LOCATION) in vec3 normal;
layout(location = UV_LOCATION) in vec2 uv;

uniform mat4 modelViewMatrix;
uniform mat4 projectionMatrix;
uniform mat3 normalMatrix;

uniform float uTime;
uniform float uWaveStrength;

out vec3 vNormal;
out vec2 vUv;
out vec3 vViewDir;

void main() {
	vec2 uvt = uv;
	float h = sin(uvt.x * 14.0 + uTime * 1.4) * cos(uvt.y * 11.0 + uTime * 1.1) * uWaveStrength;
	vec3 displaced = position + normal * h;
	vec4 mvPos = modelViewMatrix * vec4(displaced, 1.0);
	vNormal = normalize(normalMatrix * normal);
	vUv = uvt;
	vViewDir = normalize(-mvPos.xyz);
	gl_Position = projectionMatrix * mvPos;
}
