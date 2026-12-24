#version 330 core

layout(location = POSITION_LOCATION) in vec3 position;
layout(location = UV_LOCATION) in vec2 uv;

uniform mat4 modelViewMatrix;
uniform mat4 projectionMatrix;

out vec2 vUv;

void main() {
	vUv = uv;
	gl_Position = projectionMatrix * modelViewMatrix * vec4(position, 1.0);
}

