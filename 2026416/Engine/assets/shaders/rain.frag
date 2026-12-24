#version 330 core

in vec2 vUv;

uniform float uTime;
uniform vec3 uRainColor;
uniform float uIntensity;   // overall strength 0..1

out vec4 fragColor;

// simple hash
float hash(vec2 p) {
	p = fract(p * vec2(123.34, 345.45));
	p += dot(p, p + 34.345);
	return fract(p.x * p.y);
}

void main() {
	// 以屏幕空间(0..1)做雨UV，向下滚动
	vec2 uv = vUv;
	float speed = 1.8;
	uv.y += uTime * speed;

	// 多层 scale
	float streaks = 0.0;
	for (int i = 0; i < 3; ++i) {
		float scale = 6.0 + float(i) * 4.0;
		vec2 suv = uv * vec2(scale, scale * 1.5);
		// 纵向条纹：x 接近整数时亮
		float gx = fract(suv.x);
		float line = 1.0 - smoothstep(0.0, 0.08, abs(gx - 0.5));

		// y 方向用 hash 做稀疏 & 断续
		float cell = hash(floor(suv));
		float yPhase = fract(suv.y + cell);
		float drop = smoothstep(0.0, 0.15, yPhase) * smoothstep(1.0, 0.85, yPhase);

		streaks += line * drop * (0.4 + 0.6 * cell);
	}

	streaks = clamp(streaks * uIntensity * 1.4, 0.0, 1.0);

	// 轻微 vignette，边缘少一点雨
	float vign = smoothstep(0.0, 0.25, vUv.x) * smoothstep(1.0, 0.75, vUv.x) *
	             smoothstep(0.0, 0.25, vUv.y) * smoothstep(1.0, 0.7, vUv.y);
	streaks *= vign;

	vec3 col = uRainColor;
	fragColor = vec4(col, streaks);
}

