#version 330 core

in vec3 vNormal;
in vec2 vUv;

uniform vec3 uTint;
uniform float uTime;

out vec4 fragColor;

void main() {
	vec3 n = normalize(vNormal);
	vec3 lightDir = normalize(vec3(0.4, 1.0, 0.6));
	float ndl = max(dot(n, lightDir), 0.0);
	float pulse = 0.5 + 0.5 * sin(uTime * 2.0);
	vec3 base = uTint * (0.12 + 0.88 * ndl) * mix(0.85, 1.15, pulse);
	float bands = 0.5 + 0.5 * sin(vUv.x * 24.0 + uTime * 2.5);
	vec3 stripe = vec3(0.08) * bands;
	fragColor = vec4(base + stripe, 1.0);
}
