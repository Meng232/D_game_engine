#version 330 core

in vec3 vNormal;
in vec2 vUv;
in vec3 vViewDir;

uniform float uTime;
uniform sampler2D uNormalMap;
uniform vec3 uDeepColor;
uniform vec3 uShallowColor;
uniform float uFresnelPow;
uniform float uSpecIntensity;
uniform float uTile;

out vec4 fragColor;

vec3 perturbNormal(vec2 uvA, vec2 uvB) {
	vec3 a = texture(uNormalMap, uvA).rgb * 2.0 - 1.0;
	vec3 b = texture(uNormalMap, uvB).rgb * 2.0 - 1.0;
	return normalize(vec3(a.xy + b.xy, 1.0));
}

void main() {
	float t = uTime;
	vec2 uv1 = vUv * uTile + vec2(t * 0.028, t * 0.019);
	vec2 uv2 = vUv * uTile * 0.73 - vec2(t * 0.021, t * 0.031);
	vec3 tsn = perturbNormal(uv1, uv2);
	vec3 n = normalize(vNormal + vec3(tsn.x, tsn.y, 0.0) * 0.45);

	vec3 ldir = normalize(vec3(0.35, 0.88, 0.42));
	float ndl = max(dot(n, ldir), 0.0);

	float NdotV = max(dot(n, normalize(vViewDir)), 0.0);
	float fres = pow(1.0 - NdotV, uFresnelPow);

	vec3 base = mix(uDeepColor, uShallowColor, 0.28 + 0.42 * ndl);
	vec3 H = normalize(ldir + normalize(vViewDir));
	float spec = pow(max(dot(n, H), 0.0), 96.0) * uSpecIntensity;

	vec3 rgb = base * (0.22 + 0.78 * ndl) + vec3(spec) + fres * uShallowColor * 0.42;
	fragColor = vec4(rgb, 0.78);
}
