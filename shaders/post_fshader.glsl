#version 330 core
// =====================================================================
// 电影级 HDR 后处理片元着色器（参考 GottaSleep/shaders/post.frag & roompost.frag）
//   1. 8 采样成对深度 SSAO 环境光遮蔽（增强看台、塔楼、围墙与人物接缝立体感）
//   2. 多级 Mipmap HDR 泛光 Bloom（火盆、夕阳、城堡烛窗、金色飞贼自然柔光溢出）
//   3. ACES 电影胶片色调映射 + 柔和电影暗角 + Gamma 2.2 校正
// =====================================================================
in vec2 uv;
out vec4 color;

uniform sampler2D sceneColor;
uniform sampler2D sceneDepth;
uniform float zNear;
uniform float zFar;
uniform float exposure;

float linearDepth(vec2 coord)
{
	float z = texture(sceneDepth, clamp(coord, 0.001, 0.999)).r;
	return (zNear * zFar) / max(zFar - (zFar - zNear) * z, 0.0001);
}

vec3 acesToneMap(vec3 x)
{
	const float a = 2.51;
	const float b = 0.03;
	const float c = 2.43;
	const float d = 0.59;
	const float e = 0.14;
	return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main()
{
	vec3 hdr = textureLod(sceneColor, uv, 0.0).rgb;

	// ---------- 1. 屏幕空间环境光遮蔽 (Paired 8-Tap SSAO) ----------
	float d = linearDepth(uv);
	float ao = 1.0;
	if (d < 110.0) {
		vec2 px = 1.0 / vec2(textureSize(sceneColor, 0));
		float rad = clamp(1.15 / (max(d, 0.5) * px.y), 2.0, 24.0);
		float occ = 0.0;
		float range = clamp(d * 0.08, 0.25, 2.2);
		for (int i = 0; i < 4; i++) {
			float a = float(i) * 2.39996;
			vec2 off = vec2(cos(a), sin(a)) * px * rad * (0.28 + 0.22 * float(i));
			float dx = d - linearDepth(uv + off);
			float dy = d - linearDepth(uv - off);
			float sx = dx * (1.0 - smoothstep(range * 0.35, range, abs(dx)));
			float sy = dy * (1.0 - smoothstep(range * 0.35, range, abs(dy)));
			occ += smoothstep(0.015, range * 0.32, sx + sy);
		}
		float distFade = 1.0 - smoothstep(60.0, 105.0, d);
		ao = 1.0 - 0.38 * (occ * 0.25) * distFade;
	}
	hdr *= ao;

	// ---------- 2. 多级 Mipmap HDR 电影泛光 (Bloom，适度提高阈值避免开灯时砖墙过度泛光晃眼) ----------
	vec3 bloom = max(textureLod(sceneColor, uv, 2.0).rgb - 1.08, 0.0) * 0.22
			   + max(textureLod(sceneColor, uv, 4.0).rgb - 0.92, 0.0) * 0.24
			   + max(textureLod(sceneColor, uv, 5.0).rgb - 0.78, 0.0) * 0.18;
	hdr += bloom;

	// ---------- 3. 曝光 + ACES 电影色调映射 + 柔和暗角 + Gamma 2.2 ----------
	hdr *= exposure;
	vec3 mapped = acesToneMap(hdr);

	vec2 xy = uv - 0.5;
	mapped *= (1.0 - 0.30 * dot(xy, xy));

	vec3 srgb = pow(mapped, vec3(1.0 / 2.2));
	color = vec4(srgb, 1.0);
}
