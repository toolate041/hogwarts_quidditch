#version 330 core
// =====================================================================
// 全屏程序化苏格兰高地魔法天穹（支持三种天气氛围无缝切换！）
//   - skyMode == 0：【苏格兰高地晴朗白昼】（还原电影《密室》明快晴空与高地云海）
//   - skyMode == 1：【霍格沃茨魔幻黄昏】（琥珀暮光夕阳与晚霞云海）
//   - skyMode == 2：【深邃霍格沃茨星夜】（璀璨星空、明月与球场两侧璀璨灯火）
// =====================================================================
in vec2 uv;
out vec4 frag;

uniform mat4  invVP;
uniform vec3  eye;
uniform vec3  sunDir;		// 指向太阳或月亮的单位方向向量
uniform float time;
uniform int   skyMode;

float hash(vec2 p)
{
	vec3 q = fract(p.xyx * 0.1031);
	q += dot(q, q.yzx + 33.33);
	return fract((q.x + q.y) * q.z);
}

float noise(vec2 p)
{
	vec2 f = fract(p), i = floor(p);
	f = f * f * (3.0 - 2.0 * f);
	return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x),
			   mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}

float fbm(vec2 p)
{
	return 0.54 * noise(p) + 0.26 * noise(2.3 * p + 1.7)
		 + 0.13 * noise(4.9 * p - 3.1) + 0.07 * noise(10.5 * p + 5.2);
}

void main()
{
	vec4 at = invVP * vec4(uv * 2.0 - 1.0, 1.0, 1.0);
	vec3 d  = normalize(at.xyz / at.w - eye);
	float y = max(0.0, d.y);
	vec3  L = normalize(sunDir);
	float cosSun = dot(d, L);
	float sunDist = length(d - L);

	// 流动高地云层投影
	vec2 g = d.xz / (0.20 + y) * 3.2 + vec2(0.012 * time, -0.005 * time);
	float cloudRaw = fbm(g * vec2(0.85, 1.35));
	float cloud = smoothstep(0.36, 0.78, cloudRaw) * smoothstep(0.0, 0.16, y);
	float cloudDetail = 0.45 + 0.55 * noise(g * 7.5);

	vec3 sky;
	if (skyMode == 0) {
		// ---- 0. 苏格兰高地晴朗白昼（参考《场景素材.mp4》清澈高地蓝天白云） ----
		vec3 zenith  = vec3(0.115, 0.285, 0.620);
		vec3 midSky  = vec3(0.280, 0.505, 0.790);
		vec3 horizon = vec3(0.680, 0.795, 0.895);
		sky = mix(midSky, zenith, smoothstep(0.12, 0.75, y));
		sky = mix(horizon, sky, smoothstep(0.0, 0.26, y));

		// 柔和日光散射与云海光晕
		sky += vec3(0.95, 0.90, 0.78) * exp(-sunDist * 5.0) * 0.26;
		sky += vec3(1.55, 1.45, 1.25) * exp(-sunDist * 22.0) * 0.65;

		// 蓬松高地白云（背阴淡蓝灰 + 向阳暖白亮边）
		vec3 cloudShade = vec3(0.42, 0.52, 0.64);
		vec3 cloudLit   = vec3(1.02, 1.00, 0.96);
		vec3 cloudCol   = mix(cloudShade, cloudLit, smoothstep(0.25, 0.85, cloudDetail) * (0.55 + 0.45 * max(0.0, cosSun)));
		sky = mix(sky, cloudCol, cloud * 0.72);

		// 明亮高空太阳圆盘
		float disc = 1.0 - smoothstep(0.020, 0.027, sunDist);
		sky += disc * vec3(3.4, 3.1, 2.5) * (1.0 - cloud * 0.45);

		// 地平线以下柔和衔接青绿高地远雾
		sky = mix(vec3(0.56, 0.68, 0.76), sky, smoothstep(-0.10, 0.03, d.y));
	}
	else if (skyMode == 1) {
		// ---- 1. 魔幻苏格兰高地暮光黄昏 ----
		vec3 zenith  = vec3(0.045, 0.068, 0.165);
		vec3 midSky  = vec3(0.160, 0.155, 0.275);
		vec3 horizon = vec3(0.580, 0.340, 0.215);
		sky = mix(midSky, zenith, smoothstep(0.10, 0.72, y));
		sky = mix(horizon, sky, smoothstep(0.0, 0.28, y));

		float sunGlow = pow(max(0.0, cosSun), 4.0) * exp(-y * 3.8);
		sky += vec3(0.88, 0.44, 0.16) * sunGlow * 0.65;
		sky += vec3(0.95, 0.58, 0.24) * exp(-sunDist * 4.5) * 0.45;
		sky += vec3(1.60, 1.15, 0.65) * exp(-sunDist * 18.0) * 0.85;

		vec3 cloudDark = vec3(0.085, 0.080, 0.145);
		vec3 cloudLit  = vec3(0.92, 0.52, 0.26) * (0.35 + 0.95 * pow(max(0.0, cosSun), 3.0));
		vec3 cloudCol  = mix(cloudDark, cloudLit, smoothstep(0.35, 0.85, cloudDetail) * (0.35 + 0.65 * max(0.0, cosSun)));
		sky = mix(sky, cloudCol, cloud * 0.78);

		float disc = 1.0 - smoothstep(0.022, 0.029, sunDist);
		sky += disc * vec3(3.2, 2.2, 1.1) * (1.0 - cloud * 0.55);

		vec2 st = d.xz / (1.0 + y) * 440.0;
		float star = smoothstep(0.995, 1.0, hash(floor(st))) * (1.0 - smoothstep(0.05, 0.32, length(fract(st) - 0.5)));
		sky += vec3(0.65, 0.72, 0.90) * star * smoothstep(0.28, 0.75, y) * (1.0 - cloud) * 0.55;

		sky = mix(vec3(0.21, 0.17, 0.24), sky, smoothstep(-0.10, 0.03, d.y));
	}
	else {
		// ---- 2. 深邃霍格沃茨星夜 ----
		vec3 zenith  = vec3(0.010, 0.020, 0.065);
		vec3 horizon = vec3(0.068, 0.112, 0.190);
		sky = mix(horizon, zenith, smoothstep(-0.08, 0.62, y));
		sky += vec3(0.036, 0.022, 0.014) * exp(-pow(6.0 * y, 2.0));

		sky += vec3(0.11, 0.19, 0.30) * exp(-sunDist * 5.0) + vec3(0.26, 0.32, 0.42) * exp(-sunDist * 20.0);
		sky += cloud * cloudDetail * (vec3(0.042, 0.064, 0.105) + vec3(0.075, 0.105, 0.155) * pow(max(0.0, cosSun), 3.0));

		vec2 st = d.xz / (1.0 + y) * 485.0;
		float h = hash(floor(st));
		float twinkle = 0.70 + 0.30 * sin(time * 2.4 + h * 90.0);
		float star = smoothstep(0.992, 1.0, h) * (1.0 - smoothstep(0.04, 0.32, length(fract(st) - 0.5)));
		sky += vec3(0.75, 0.85, 1.0) * star * twinkle * smoothstep(0.05, 0.45, y) * (1.0 - cloud * 0.9) * 1.4;

		float disc = 1.0 - smoothstep(0.020, 0.024, sunDist);
		sky += disc * vec3(1.85, 1.95, 2.15) * (0.90 + 0.16 * noise(d.xz * 260.0)) * (1.0 - cloud * 0.45);

		sky = mix(vec3(0.048, 0.082, 0.132), sky, smoothstep(-0.10, 0.02, d.y));
	}

	frag = vec4(sky, 1.0);
}
