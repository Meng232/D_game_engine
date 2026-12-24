#version 330 core

layout(location = POSITION_LOCATION) in vec3 position;

uniform mat4 modelViewMatrix;
uniform mat4 projectionMatrix;
uniform float time;

void main() {
    vec4 pos = vec4(position ,1.0f);

	pos.x += time;

	gl_Position = projectionMatrix * modelViewMatrix * pos;
}
