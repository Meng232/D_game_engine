#version 330 core

layout(location = POSITION_LOCATION) in vec3 position;
layout(location = NORMAL_LOCATION) in vec3 normal;
layout(location = UV_LOCATION) in vec2 uv;

uniform mat4 modelViewMatrix;
uniform mat4 projectionMatrix;
uniform mat3 normalMatrix;
uniform mat4 modelMatrix;

out vec3 vNormal;
out vec2 vUv;
out vec3 vWorldPos;
/// 几何局部坐标（未乘 model）；贴相机平面雨用 XY 与屏上下对齐，避免俯视时世界 Y 在面上不变导致 fall/across 退化
out vec3 vLocalPos;

void main() {
	vNormal = normalize(normalMatrix * normal);
	vUv = uv;
	vLocalPos = position;
	vWorldPos = (modelMatrix * vec4(position, 1.0)).xyz;
	gl_Position = projectionMatrix * modelViewMatrix * vec4(position, 1.0);
}
