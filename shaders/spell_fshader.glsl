#version 330 core
// =====================================================================
// 霍格沃茨魔法特效片元着色器（加法混合 HDR 输出 -> 自动触发电影级 Mipmap Bloom）
//   参考《霍格沃茨之遗》与《哈利·波特》影视魔咒 VFX：
//   mode 0: 变形镜头光晕 + 杖尖六芒星爆闪 (Anamorphic Optical Wand Flare)
//   mode 1: 噪声扰动软边扩散魔力冲击波纹 (Turbulent Radial Shockwave)
//   mode 2: UV 高速滚动的扭曲电光魔咒带 / 白色拉扯感牵引魔丝 (Flowing Energy Ribbon)
//   mode 3: 柔和动态拖尾魔法火花 / 星尘粒子 (Soft Volumetric Spark Streak)
// =====================================================================
in vec2 vUV;
in vec4 vColor;
in vec2 vParams;

uniform float time;

out vec4 fColor;

float vhash(vec2 p)
{
	vec3 q = fract(p.xyx * 0.1031);
	q += dot(q, q.yzx + 33.33);
	return fract((q.x + q.y) * q.z);
}

float vnoise(vec2 p)
{
	vec2 f = fract(p), i = floor(p);
	f = f * f * (3.0 - 2.0 * f);
	return mix(mix(vhash(i), vhash(i + vec2(1.0, 0.0)), f.x),
			   mix(vhash(i + vec2(0.0, 1.0)), vhash(i + vec2(1.0, 1.0)), f.x), f.y);
}

float fbm(vec2 p)
{
	return vnoise(p) * 0.65 + vnoise(p * 2.13 + vec2(7.3, 4.1)) * 0.35;
}

void main()
{
	int mode = int(vParams.x + 0.5);
	vec3 col = vec3(0.0);

	if (mode == 0) {
		// -------- 0. 影视级杖尖变形镜头光晕 + 六芒星芒爆闪 --------
		vec2 p = vUV * 2.0 - 1.0;
		float r = length(p);
		if (r > 1.0) discard;

		float edge = smoothstep(1.0, 0.68, r);
		float core = exp(-r * r * 38.0) * 2.8;
		float halo = exp(-r * 4.2) * 0.85;

		// 经典电影水平宽银幕变形光晕 (Anamorphic Streak)
		float anamorphic = exp(-abs(p.y) * 24.0) * exp(-abs(p.x) * 2.0) * 1.55;

		// 细锐星芒衍射尖刺（轻微随时间微旋）
		float a = time * 1.4;
		float ca = cos(a), sa = sin(a);
		vec2 r1 = vec2(p.x * ca - p.y * sa, p.x * sa + p.y * ca);
		vec2 r2 = vec2(p.x * 0.5 - p.y * 0.866, p.x * 0.866 + p.y * 0.5);
		float star1 = exp(-abs(r1.x * r1.y) * 120.0) * exp(-r * 3.2);
		float star2 = exp(-abs(r2.x * r2.y) * 120.0) * exp(-r * 3.6);
		float stars = max(star1, star2) * 0.90;

		vec3 hotWhite = vec3(1.0, 1.0, 1.0) * (core + stars * 0.55);
		vec3 tinted   = vColor.rgb * (halo + anamorphic + stars * 0.75);
		col = (hotWhite + tinted) * edge * vColor.a;
	}
	else if (mode == 1) {
		// -------- 1. 噪声扰动软边扩散魔法冲击波纹 --------
		vec2 p = vUV * 2.0 - 1.0;
		float r = length(p);
		if (r > 1.0) discard;

		float ang = atan(p.y, p.x);
		float warp = (fbm(vec2(ang * 2.6, time * 3.8 + vParams.y)) - 0.5) * 0.14;
		float ringR = 0.70 + warp;
		float ring  = exp(-pow((r - ringR) * 13.5, 2.0));
		float mist  = exp(-pow((r - ringR + 0.11) * 5.2, 2.0)) * 0.36;
		float shimmer = 0.70 + 0.50 * vnoise(vec2(ang * 5.0 + time * 6.0, r * 6.0));
		float edge = smoothstep(1.0, 0.86, r);

		vec3 hotCore = vec3(1.0) * ring * 0.95;
		col = (hotCore + vColor.rgb * (ring * 1.15 + mist)) * shimmer * edge * vColor.a;
	}
	else if (mode == 2) {
		// -------- 2. UV 高速滚动的魔法能量光带 / 闪电电弧 / 白色牵引魔丝 --------
		float u = vUV.x;
		float v = vUV.y;
		float scroll = vParams.y;	// >0 向前发射，<0 由飞贼高速回吸流向魔杖！

		float n1 = fbm(vec2(u * 9.5 - time * scroll, v * 2.2 + time * 1.4));
		float n2 = vnoise(vec2(u * 22.0 - time * scroll * 1.65, v * 3.6 - time * 2.0));

		// 柔和有机纤维扭动（打破机械直线感）
		float jitter = (n1 - 0.5) * 0.34;
		float d = abs((v - 0.5) * 2.0 + jitter);

		float filament = exp(-d * d * 28.0) * (0.72 + 0.65 * n2);
		float fiber    = exp(-d * 4.4) * (0.40 + 0.92 * n1);
		float aura     = exp(-d * 2.1) * 0.30;

		float endFade = smoothstep(0.0, 0.055, u) * smoothstep(1.0, 0.945, u);
		float edgeFade = smoothstep(1.0, 0.78, abs((v - 0.5) * 2.0));

		vec3 hotWhite = vec3(1.0, 1.0, 1.0) * filament * 1.85;
		vec3 energy   = vColor.rgb * (fiber + aura);
		col = (hotWhite + energy) * endFade * edgeFade * vColor.a;
	}
	else {
		// -------- 3. 柔和体积拖尾火花 / 魔力微尘 --------
		vec2 p = vUV * 2.0 - 1.0;
		float r = length(p);
		if (r > 1.0) discard;

		float edge = smoothstep(1.0, 0.45, r);
		float core = exp(-r * r * 20.0) * 1.85;
		float glow = exp(-r * 3.8) * 0.65;
		col = (vec3(1.0) * core + vColor.rgb * glow) * edge * vColor.a;
	}

	if (dot(col, vec3(1.0)) < 0.002) discard;
	fColor = vec4(col, 1.0);
}
