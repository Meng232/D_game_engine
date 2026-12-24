#version 330 core

// 暴雨：世界 −Y 下落；单格随机 + jitter（你反馈较好的版本），不做双线性插值以免发糊

in vec3 vNormal;
in vec2 vUv;
in vec3 vWorldPos;
in vec3 vLocalPos;

uniform float uTime;
uniform vec3 uRainColor;
uniform float uIntensity;
uniform vec2 uWind;
uniform sampler2D uNoiseTex;
uniform float opacity;
/// 1.0：与 examples/animation 雨盒（约 1.15 尺度）一致；全屏大平面用较小值把格子“放大”到同观感
uniform float uSpatialScale;
/// 0：世界坐标（立方体表面）；1：局部 XY（贴相机 PlaneGeometry，local Y 为屏“上”，与重力视觉效果一致）
uniform float uRainCoordSpace;
/// 乘在 fall 里 −uTime*12 一项上；1.0 为默认，>1 雨下落更快（不动噪声卷动）
uniform float uFallTimeScale;
/// 仅 uRainCoordSpace=1：与 PlaneGeometry 宽高一致，用 (vUv-0.5)*size 驱动雨场，避免 vLocalPos/插值与 σ 混用产生弯钩
uniform vec2 uRainPlaneSize;

out vec4 fragColor;

// wCells：乘 uSpatialScale；across 内风项也用 wCells，避免与未缩放坐标混频导致格边界弯折
// jitterMul：全屏粗雨（σ≪1）时格内 jitter 仍用 7.5 会把 fract 搅成弯钩；局部模式乘 σ 拉直
float rainLayer(vec2 wCells, float fallBase, float scaleAcross, float scaleFall, float time, float cellMul, float jitterMul) {
	// 噪声只随空间变、不随时间卷 UV：避免贴图平移 + 周期拼接产生「打转」感；动画只交给 fall / 风平移
	float nA = texture(uNoiseTex, wCells * 0.11 * cellMul + vec2(0.31, 0.07)).r;
	float nB = texture(uNoiseTex, wCells * 0.17 * cellMul + vec2(3.7, 1.9)).g;
	float nC = texture(uNoiseTex, wCells * 0.25 + vec2(8.2, 4.4)).b;
	float across = (wCells.x * 5.4 + wCells.y * 4.8) * scaleAcross + (nA - 0.5) * 4.2 + (nB - 0.5) * 2.8 + nC * 1.3;
	across += dot(uWind, wCells) * 1.6 + time * (uWind.x * 0.72 + uWind.y * 0.46);

	// 略疏：同样面积下雨丝条数少一点
	vec2 u0 = vec2(across * 0.78, fallBase * scaleFall * 0.80);
	vec2 cell = floor(u0);
	vec2 nCell = cell * (0.031 * cellMul) + vec2(0.13, 0.27);

	vec2 jitter = vec2(
		(texture(uNoiseTex, nCell).r - 0.5) * 0.62 * jitterMul,
		texture(uNoiseTex, nCell + vec2(0.71, 0.19)).r * 7.5 * jitterMul
	);
	vec2 u = u0 + jitter;
	vec2 f = fract(u) - 0.5;

	vec2 nuv = cell * 0.034 + vec2(0.09, 0.21);
	float rnd = texture(uNoiseTex, nuv).r;
	float rnd2 = texture(uNoiseTex, nuv + vec2(0.37, 0.53)).g;
	float rnd3 = texture(uNoiseTex, nuv + vec2(0.19, 0.61)).b;
	float rnd4 = texture(uNoiseTex, nuv + vec2(0.53, 0.11)).r;

	float cx = f.x - (rnd - 0.5) * 0.38 * jitterMul;
	// 雨丝加粗，同格内更易看见
	float thick = mix(0.020, 0.078, rnd2);
	float line = 1.0 - smoothstep(0.0, thick, abs(cx));

	// 雨段更短：格内留白多，连续看不会像整片水流
	float yStart = mix(0.36, 0.50, rnd3);
	float yEnd = mix(0.20, 0.36, rnd2);
	float lenMask = smoothstep(-0.5, -yStart, f.y) * (1.0 - smoothstep(yEnd, 0.32, f.y));

	// 沿下落方向 f.y 增大：多数在格内约一半之后快速消失，不「画满」到格底（ rnd4 定每滴截断起点）
	float cutStart = mix(-0.20, 0.04, rnd4);
	float tailFade = 1.0 - smoothstep(cutStart, cutStart + 0.24, f.y);
	lenMask *= tailFade;

	return line * lenMask * (0.38 + 0.62 * rnd);
}

void main() {
	if (uRainCoordSpace > 0.5) {
		// 单平面全屏雨：用 UV 推米制坐标，across/fall/wCells 同源；关 jitter 避免 fract 被 7.5 搅成 C 形
		vec2 uvM = (vUv - 0.5) * uRainPlaneSize;
		vec2 wCellsLoc = uvM * uSpatialScale;
		float fallWindLoc = dot(wCellsLoc, uWind) * 2.2;
		float fall = -uvM.y * 26.0 - uTime * 12.0 * uFallTimeScale + fallWindLoc;
		vec2 wCells = wCellsLoc;
		float jitterMul = 0.0;
		float a = 0.0;
		a += rainLayer(wCells, fall, 1.127, 0.93, uTime, 1.0, jitterMul);
		a += rainLayer(wCells, fall + 14.3, 1.683, 1.41, uTime, 1.37, jitterMul) * 0.82;
		a += rainLayer(wCells, fall + 31.7, 2.15, 1.88, uTime, 0.83, jitterMul) * 0.22;
		a = clamp(a * uIntensity * 0.62, 0.0, 1.0);
		float flicker = pow(max(0.0, sin(uTime * 1.5 + texture(uNoiseTex, wCells * 0.06).r * 6.28318)), 20.0);
		vec3 col = uRainColor * (1.0 + flicker * 0.28);
		float alpha = clamp(a * 1.18, 0.0, 1.0) * opacity;
		fragColor = vec4(col, alpha);
		return;
	}
	vec3 p = vWorldPos;
	vec2 wWind = p.xz + uWind * p.y * 0.22;
	vec2 wCells = wWind * uSpatialScale;
	float fallWind = dot(wWind, uWind) * 2.2;
	float fall = -p.y * 26.0 - uTime * 12.0 * uFallTimeScale + fallWind;

	float jitterMul = 1.0;

	float a = 0.0;
	a += rainLayer(wCells, fall, 1.127, 0.93, uTime, 1.0, jitterMul);
	a += rainLayer(wCells, fall + 14.3, 1.683, 1.41, uTime, 1.37, jitterMul) * 0.82;
	a += rainLayer(wCells, fall + 31.7, 2.15, 1.88, uTime, 0.83, jitterMul) * 0.22;

	a = clamp(a * uIntensity * 0.62, 0.0, 1.0);

	float up = abs(normalize(vNormal).y);
	a *= mix(1.0, 0.5, smoothstep(0.78, 1.0, up));

	// 竖直渐变：animation 里盒子曾固定在低 world Y，用 vWorldPos.y 即可；雨盒跟相机后整盒抬高，
	// 绝对高度失效。改用未缩放几何局部 Y（轴对齐时即「相对壳中心」的上下），侧面自下而上变亮、底面压暗。
	float hFade = smoothstep(-0.52, 0.48, vLocalPos.y);
	a *= mix(0.38, 1.0, hFade);

	float flicker = pow(max(0.0, sin(uTime * 1.5 + texture(uNoiseTex, wWind * 0.06).r * 6.28318)), 20.0);
	vec3 col = uRainColor * (1.0 + flicker * 0.28);

	float alpha = clamp(a * 1.18, 0.0, 1.0) * opacity;
	fragColor = vec4(col, alpha);
}
