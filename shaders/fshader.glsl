#version 330 core
// =====================================================================
// 主场景写实 Cook-Torrance PBR 片元着色器（线性 HDR 输出）
//   1. Cook-Torrance GGX 微表面金属度/粗糙度光照（真实金/木/石/织物材质感）
//   2. 2048x2048 实时阴影贴图 + 3x3 PCF 软阴影过滤
//   3. 表面程序化微细节（参考 GottaSleep/shaders/site.frag）：
//      - 高地坡度岩草自动融合、石砌底部潮湿青苔老化、织物天鹅绒边缘光泽
//      - 远景霍格沃茨城堡自动点亮温暖烛光拱窗！
//   4. 半球天光环境反射 + 4 盏闪烁魔法火盆点光源 + 高度衰减高地大气雾
// =====================================================================
in vec3 wp;
in vec3 normal;
in vec2 texCoord;
in vec4 lightSpacePos;

out vec4 fColor;

struct Material {
	vec3  color;
	float roughness;
	float metallic;
	vec3  emissive;
	int   surfaceType;	// 0=标准 1=高地地形 2=风化石砌 3=霍格沃茨城堡(烛光窗) 4=松针植被 5=织物 6=黑湖 7=球场草坪 8=橡木板墙 9=火把烈焰
};
uniform Material material;

uniform int       useTexture;
uniform sampler2D texture1;
uniform sampler2D shadowMap;
uniform int       receiveShadow;

uniform vec3  eye_position;
uniform vec3  sunDir;			// 指向主光源（夕阳或明月）的单位向量
uniform vec3  sunColor;			// 主光源 HDR 辐射强度
uniform vec3  skyAmbient;		// 天顶环境光
uniform vec3  groundAmbient;	// 地面反弹环境光

#define NUM_FIRE 4
uniform int   fireOn;
uniform vec3  firePos[NUM_FIRE];
uniform vec3  fireColor;
uniform vec3  spellLightPos;
uniform vec3  spellLightColor;

uniform vec3  fogColor;
uniform vec3  fogSunColor;
uniform float fogDensity;
uniform int   skyMode;		// 0=晴朗白昼 1=魔幻黄昏 2=璀璨星夜
uniform float uTime;

const float PI = 3.14159265359;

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

// ---------- 3x3 PCF 实时阴影贴图采样 ----------
float calcShadow(vec4 lsPos, vec3 N, vec3 L)
{
	if (receiveShadow == 0) return 0.0;
	vec3 proj = lsPos.xyz / lsPos.w;
	proj = proj * 0.5 + 0.5;
	if (proj.z > 0.998 || proj.x < 0.0 || proj.x > 1.0 || proj.y < 0.0 || proj.y > 1.0)
		return 0.0;

	float bias = max(0.0018 * (1.0 - max(dot(N, L), 0.0)), 0.0005);
	vec2 texel = 1.0 / vec2(textureSize(shadowMap, 0));
	float occ = 0.0;
	occ += (proj.z - bias > texture(shadowMap, proj.xy).r) ? 1.0 : 0.0;
	occ += (proj.z - bias > texture(shadowMap, proj.xy + vec2(-texel.x, -texel.y)).r) ? 1.0 : 0.0;
	occ += (proj.z - bias > texture(shadowMap, proj.xy + vec2( texel.x, -texel.y)).r) ? 1.0 : 0.0;
	occ += (proj.z - bias > texture(shadowMap, proj.xy + vec2(-texel.x,  texel.y)).r) ? 1.0 : 0.0;
	occ += (proj.z - bias > texture(shadowMap, proj.xy + vec2( texel.x,  texel.y)).r) ? 1.0 : 0.0;
	return occ * 0.2;
}

// ---------- Cook-Torrance GGX 微表面 BRDF ----------
float distGGX(float NdotH, float rough)
{
	float a  = rough * rough;
	float a2 = a * a;
	float d  = NdotH * NdotH * (a2 - 1.0) + 1.0;
	return a2 / (PI * d * d + 1e-6);
}

float geomSchlick(float NdotV, float rough)
{
	float r = rough + 1.0;
	float k = (r * r) / 8.0;
	return NdotV / (NdotV * (1.0 - k) + k);
}

vec3 evalPBR(vec3 N, vec3 V, vec3 L, vec3 radiance, vec3 albedo, float rough, float metal)
{
	float NdotL = max(dot(N, L), 0.0);
	if (NdotL <= 0.0) return vec3(0.0);
	float NdotV = max(dot(N, V), 0.001);
	vec3  H     = normalize(V + L);
	float NdotH = max(dot(N, H), 0.0);
	float HdotV = max(dot(H, V), 0.0);

	vec3  F0 = mix(vec3(0.04), albedo, metal);
	vec3  F  = F0 + (1.0 - F0) * pow(1.0 - HdotV, 5.0);
	float D  = distGGX(NdotH, rough);
	float G  = geomSchlick(NdotV, rough) * geomSchlick(NdotL, rough);

	vec3 spec = (D * G * F) / (4.0 * NdotV * NdotL + 0.001);
	vec3 kD   = (vec3(1.0) - F) * (1.0 - metal);
	return (kD * albedo / PI + spec) * radiance * NdotL;
}

// ---------- 远景霍格沃茨城堡温暖烛光拱窗（参考 GottaSleep/site.frag） ----------
vec3 castleWindows(vec3 p, vec3 N)
{
	if (abs(N.y) > 0.35 || p.y < 14.0) return vec3(0.0);
	float u = (abs(N.x) > 0.7) ? p.z : p.x;
	vec2 cell = vec2(u / 3.2, p.y / 4.2);
	float id = vhash(floor(cell) + vec2(17.0, 53.0));
	if (id < 0.62) return vec3(0.0);
	vec2 f = fract(cell) - vec2(0.5, 0.45);
	// 哥特尖顶窄拱窗轮廓
	float archW = 0.22 * (1.0 - 0.55 * smoothstep(0.05, 0.34, f.y));
	if (abs(f.x) > archW || f.y < -0.32 || f.y > 0.34) return vec3(0.0);
	float mullions = 0.72 + 0.28 * smoothstep(0.015, 0.045, abs(f.x));
	float warm = 0.65 + 0.65 * fract(id * 83.0);
	vec3 col = mix(vec3(2.2, 1.25, 0.42), vec3(2.8, 1.75, 0.72), fract(id * 29.0));
	float nightBoost = (skyMode == 2) ? 1.55 : ((skyMode == 1) ? 0.85 : 0.12);
	return col * mullions * warm * nightBoost;
}

// ---------- 基于屏幕空间导数的无切线实时凹凸法线扰动 ----------
vec3 applyBumpRelief(vec3 N, vec3 pos, float h, float strength)
{
	vec3 dpdx = dFdx(pos);
	vec3 dpdy = dFdy(pos);
	float dhdx = dFdx(h);
	float dhdy = dFdy(h);
	vec3 r1 = cross(dpdy, N);
	vec3 r2 = cross(N, dpdx);
	float det = dot(dpdx, r1);
	if (abs(det) < 1e-6) return N;
	vec3 surfGrad = sign(det) * (dhdx * r1 + dhdy * r2);
	float absDet = abs(det);
	float gLen = length(surfGrad);
	if (gLen > 0.35 * absDet) {
		surfGrad *= (0.35 * absDet) / max(gLen, 1e-6);
	}
	return normalize(absDet * N - surfGrad * strength);
}

void main()
{
	vec3 V    = normalize(eye_position - wp);
	vec3 N    = normalize(normal);
	if (dot(N, V) < 0.0) N = -N;

	// ---------- 0. 中世纪火把立体黑体活火（独立快速着色输出） ----------
	if (material.surfaceType == 9) {
		float h = clamp(texCoord.y, 0.0, 1.0);
		float worldSeed = wp.x * 0.37 + wp.z * 0.29;
		float n1 = vnoise(vec2(texCoord.x * 4.5 + worldSeed, h * 3.6 - uTime * 1.75));
		float n2 = vnoise(vec2(texCoord.x * 9.5 - uTime * 0.55 + worldSeed * 1.7, h * 7.5 - uTime * 3.1));
		float turb = n1 * 0.65 + n2 * 0.35;

		// 焰尖温和舒展，避免急促碎裂
		if (h > 0.70 && (h - 0.64) > turb * 0.68) discard;

		float coreView = pow(max(dot(N, V), 0.0), 1.15);
		float temp = clamp((1.04 - h * 0.90) * (0.76 + 0.34 * turb) * (0.68 + 0.40 * coreView), 0.0, 1.0);

		vec3 colTip  = vec3(0.58, 0.24, 0.10);
		vec3 colMid  = vec3(1.18, 0.56, 0.20);
		vec3 colBody = vec3(1.85, 1.18, 0.54);
		vec3 colCore = vec3(2.45, 1.98, 1.28);

		vec3 fireCol = mix(colTip, colMid, smoothstep(0.08, 0.38, temp));
		fireCol = mix(fireCol, colBody, smoothstep(0.36, 0.70, temp));
		fireCol = mix(fireCol, colCore, smoothstep(0.68, 0.96, temp));

		float flickerI = 0.94 + 0.07 * vnoise(vec2(uTime * 2.3, worldSeed));
		fireCol *= material.emissive * flickerI;

		float fDist = length(eye_position - wp);
		float fAtten = exp(-max(wp.y, 0.0) * 0.018);
		float fFogAmt = 1.0 - exp(-pow(fogDensity * fDist, 1.65) * (0.45 + 0.55 * fAtten));
		fireCol = mix(fireCol, fogColor, clamp(fFogAmt * 0.55, 0.0, 0.75));
		fColor = vec4(fireCol, 1.0);
		return;
	}

	// 将 sRGB 纹理与基础颜色转换至线性空间进行物理光照计算
	vec3 albedo = pow(max(material.color, vec3(0.0)), vec3(2.2));
	float texLum = 0.5;
	float texAlpha = 1.0;
	if (useTexture == 1) {
		vec4 rawTex4 = texture(texture1, texCoord);
		vec3 rawTex  = rawTex4.rgb;
		texAlpha     = rawTex4.a;
		texLum = dot(rawTex, vec3(0.299, 0.587, 0.114));
		vec3 tex = pow(max(rawTex, vec3(0.0)), vec3(2.2));
		albedo *= tex;
	}

	float rough = clamp(material.roughness, 0.06, 0.98);
	float metal = clamp(material.metallic, 0.0, 1.0);
	vec3  extraEmissive = vec3(0.0);

	// ---------- 按材质类别施加写实微细节与老化效果 ----------
	int st = material.surfaceType;
	if (st == 1) {
		// 苏格兰高地山谷：陡坡与高海拔裸露青灰山岩，平缓谷地为哑光细腻苔原草皮
		float slope = 1.0 - clamp(N.y, 0.0, 1.0);
		float rockMask = smoothstep(0.14, 0.36, slope) + smoothstep(14.0, 28.0, wp.y) * 0.45;
		rockMask = clamp(rockMask, 0.0, 1.0);
		float n1 = vnoise(wp.xz * 0.14);
		float n2 = vnoise(wp.xz * 0.85);
		N = applyBumpRelief(N, wp, texLum * 0.65 + n2 * 0.35, 0.14);
		vec3 rockCol = vec3(0.095, 0.098, 0.112) * (0.65 + 0.55 * n1 + 0.20 * n2);
		albedo = mix(albedo * (0.84 + 0.26 * n1 + 0.10 * n2), rockCol, rockMask);
		rough = mix(0.94, 0.84, rockMask);
	}
	else if (st == 2 || st == 3) {
		// 古堡风化石砌：柔和凹凸受光（去锐角反光刺眼感）+ 哑光石材粗糙度 + 温和底边潮湿
		float grain = vnoise(wp.xz * 2.2 + wp.y * 1.9);
		float micro = vnoise(wp.xz * 9.5 + wp.y * 8.5);
		float hStone = texLum * 0.85 + grain * 0.10 + micro * 0.05;
		N = applyBumpRelief(N, wp, hStone, (st == 2) ? 0.18 : 0.15);
		float damp  = smoothstep(0.0, 2.2, wp.y);
		albedo *= (0.82 + 0.18 * damp) * (0.92 + 0.14 * grain);
		rough = clamp(max(rough, 0.92) + (1.0 - texLum) * 0.06, 0.91, 0.99);
		if (st == 3) {
			extraEmissive += castleWindows(wp, N);
		}
	}
	else if (st == 8) {
		// 环廊、看台深橡木横板墙与场外树干树皮：深邃纹理凹凸法线受光
		float wGrain = vnoise(vec2(wp.x * 0.8 + wp.z * 0.8, wp.y * 10.0));
		N = applyBumpRelief(N, wp, texLum * 0.86 + wGrain * 0.14, 0.38);
		albedo *= (0.90 + 0.18 * wGrain);
		rough = clamp(rough + (1.0 - texLum) * 0.12, 0.55, 0.96);
	}
	else if (st == 4) {
		// 高地松针枝叶与精细草叶簇：RGBA 羽化镂空裁剪 + 清晰叶脉凹凸受光
		if (useTexture == 1 && texAlpha < 0.36) discard;
		if (useTexture == 1) {
			N = applyBumpRelief(N, wp, texLum, 0.24);
		}
		float leaf = vnoise(wp.xz * 1.8 + vec2(0.4, 1.1) * wp.y) * 0.65 + vnoise(wp.xz * 5.2) * 0.35;
		albedo *= (useTexture == 1) ? (0.84 + 0.30 * leaf) : (0.58 + 0.78 * leaf);
	}
	else if (st == 5) {
		// 巫师羊毛长袍与厚重织物帷幔：高频清晰编织肌理 + 柔和织物凹凸 + 天鹅绒边缘漫反光
		float weave = vnoise(wp.xz * 26.0 + wp.y * 26.0);
		N = applyBumpRelief(N, wp, texLum * 0.55 + weave * 0.45, 0.12);
		albedo *= (0.90 + 0.18 * weave);
		float rim = pow(1.0 - max(dot(N, V), 0.0), 3.2);
		extraEmissive += albedo * rim * ((skyMode == 2) ? 0.18 : 0.24);
	}
	else if (st == 6) {
		// 苏格兰黑湖动态波纹水面：多层微风波纹法线扰动 + 城堡倒影微光 + 湖面高光
		vec2 w1 = wp.xz * 0.22 + vec2(uTime * 0.38, -uTime * 0.22);
		vec2 w2 = wp.xz * 0.56 + vec2(-uTime * 0.26, uTime * 0.44);
		vec2 w3 = wp.xz * 1.35 + vec2(uTime * 0.52, uTime * 0.31);
		float hC = vnoise(w1) * 0.52 + vnoise(w2) * 0.32 + vnoise(w3) * 0.16;
		float hX = vnoise(w1 + vec2(0.18, 0.0)) * 0.52 + vnoise(w2 + vec2(0.18, 0.0)) * 0.32 + vnoise(w3 + vec2(0.18, 0.0)) * 0.16;
		float hZ = vnoise(w1 + vec2(0.0, 0.18)) * 0.52 + vnoise(w2 + vec2(0.0, 0.18)) * 0.32 + vnoise(w3 + vec2(0.0, 0.18)) * 0.16;
		N = normalize(vec3((hC - hX) * 0.72, 1.0, (hC - hZ) * 0.72));
		albedo = (skyMode == 2) ? vec3(0.015, 0.028, 0.048)
			   : ((skyMode == 0) ? vec3(0.028, 0.068, 0.095) : vec3(0.020, 0.036, 0.048));
		rough = 0.085;
		metal = 0.05;

		// 霍格沃茨悬崖城堡暖金烛光窗在黑湖上的粼粼拉长倒影
		float castleSpan = exp(-pow((wp.x + 4.0) / 56.0, 2.0)) * smoothstep(-94.0, -148.0, wp.z);
		float streak = pow(max(0.0, vnoise(vec2(wp.x * 0.42, wp.z * 0.14 - uTime * 0.65))), 3.4);
		float sparkle = pow(max(0.0, sin(wp.x * 1.15 + hC * 8.0) * cos(wp.z * 0.45 - uTime * 1.6)), 6.0);
		vec3 castleGlow = vec3(1.55, 0.92, 0.34) * ((skyMode == 2) ? 1.45 : ((skyMode == 1) ? 0.72 : 0.18));
		extraEmissive += castleGlow * castleSpan * (streak * 0.55 + sparkle * 0.45);

		// 菲涅耳天穹倒影强化（平视黑湖时呈镜面反光，俯视呈深邃湖蓝）
		float fres = pow(1.0 - max(dot(N, V), 0.0), 4.0);
		vec3 skyRef = (skyMode == 2) ? vec3(0.11, 0.18, 0.34)
					: ((skyMode == 0) ? vec3(0.45, 0.68, 0.92) : vec3(0.62, 0.40, 0.26));
		extraEmissive += skyRef * fres * 0.68;
	}
	else if (st == 7) {
		// 魁地奇专业赛场草坪：高清草叶凹凸质感 + 柔和哑光剪草条纹 + 门柱区与中圈微泥土磨损
		float microGrass = vnoise(wp.xz * 12.0);
		N = applyBumpRelief(N, wp, texLum * 0.72 + microGrass * 0.28, 0.16);
		float stripe = 0.965 + 0.035 * smoothstep(-0.25, 0.25, sin(wp.x * 0.45));
		float blade  = 0.92 + 0.14 * vnoise(wp.xz * 2.6) + 0.06 * vnoise(wp.xz * 9.5);
		// 东西两端 6 门柱下方与中圈自然踩踏微泥土区
		float dGoalE = length(vec2((wp.x - 58.0) / 8.5, wp.z / 16.0));
		float dGoalW = length(vec2((wp.x + 58.0) / 8.5, wp.z / 16.0));
		float dMid   = length(wp.xz / 7.5);
		float wear = max(max(exp(-dGoalE * dGoalE), exp(-dGoalW * dGoalW)) * 0.42,
						 exp(-dMid * dMid) * 0.18);
		wear *= (0.65 + 0.55 * vnoise(wp.xz * 0.38));
		vec3 mudCol = vec3(0.11, 0.082, 0.052);
		albedo = mix(albedo * stripe * blade, mudCol, clamp(wear, 0.0, 0.46));
		rough = mix(0.90, 0.96, clamp(wear, 0.0, 1.0));
	}

	// ---------- 1. 主光源（夕阳 / 月光）+ 实时 3x3 PCF 阴影 ----------
	vec3  L      = normalize(sunDir);
	float shadow = calcShadow(lightSpacePos, N, L);
	vec3  Lo     = evalPBR(N, V, L, sunColor, albedo, rough, metal) * (1.0 - shadow * 0.86);

	// 植被略微透光（Subsurface wrap）
	if (st == 4) {
		float wrap = max(0.0, (dot(N, L) + 0.45) / 1.45);
		Lo += albedo * sunColor * wrap * 0.20 * (1.0 - shadow * 0.6);
	}

	// ---------- 2. 四角魔法火盆暖光点光源（柔和衰减 + 哑光砖面柔光抑制，消除开灯场景刺眼晃眼） ----------
	if (fireOn == 1) {
		float maxD2 = (skyMode == 2) ? 4200.0 : 2600.0;
		for (int i = 0; i < NUM_FIRE; i++) {
			vec3  toL = firePos[i] - wp;
			float d2  = dot(toL, toL);
			if (d2 > maxD2) continue;
			float d   = sqrt(d2);
			float att = (skyMode == 2)
						? (1.0 / (2.4 + 0.028 * d + 0.0032 * d2))
						: (1.0 / (2.2 + 0.032 * d + 0.0042 * d2));
			float fireMatScale = (st == 2) ? 0.52 : 0.82;
			float fireRough = (st == 2) ? 0.97 : rough;
			Lo += evalPBR(N, V, toL / d, fireColor * att * fireMatScale, albedo, fireRough, metal);
		}
	}

	// ---------- 2B. 实时动态魔咒蓝白点光源（施法瞬间照亮魔杖、扫帚柄与周边场景） ----------
	if (dot(spellLightColor, spellLightColor) > 0.001) {
		vec3  toS = spellLightPos - wp;
		float d2  = dot(toS, toS);
		if (d2 < 900.0) {
			float d = sqrt(d2 + 0.04);
			float att = 1.0 / (0.12 + 0.18 * d + 0.14 * d2);
			Lo += evalPBR(N, V, toS / d, spellLightColor * att, albedo, rough, metal);
		}
	}

	// ---------- 3. 半球环境天光 + 金属反射天穹渐变 ----------
	float hemi = N.y * 0.5 + 0.5;
	vec3  envDiffuse = mix(groundAmbient, skyAmbient, hemi);
	vec3  ambient = envDiffuse * albedo * (1.0 - metal * 0.72);

	// 金属表面近似环境反射（古铜金球门、金色飞贼反射夕阳与天光！）
	vec3 R = reflect(-V, N);
	vec3 envSpecCol = mix(groundAmbient, skyAmbient * 1.8, clamp(R.y * 0.5 + 0.5, 0.0, 1.0));
	envSpecCol += sunColor * pow(max(dot(R, L), 0.0), mix(8.0, 64.0, 1.0 - rough)) * 0.25;
	vec3 F0 = mix(vec3(0.04), albedo, metal);
	vec3 F_env = F0 + (max(vec3(1.0 - rough), F0) - F0) * pow(1.0 - max(dot(N, V), 0.0), 5.0);
	float envSpecScale = (st == 2) ? 0.12 : (0.35 + 0.65 * metal);
	ambient += envSpecCol * F_env * envSpecScale;

	vec3 color = ambient + Lo + material.emissive + extraEmissive;

	// ---------- 4. 高度衰减苏格兰高地大气雾（远山与城堡自然融入暮霭） ----------
	float dist = length(eye_position - wp);
	float heightAtten = exp(-max(wp.y, 0.0) * 0.018);
	float fogAmt = 1.0 - exp(-pow(fogDensity * dist, 1.65) * (0.45 + 0.55 * heightAtten));
	float sunScatter = pow(max(dot(-V, L), 0.0), 5.0);
	vec3  haze = mix(fogColor, fogSunColor, sunScatter * 0.65);
	color = mix(color, haze, clamp(fogAmt, 0.0, 0.94));

	fColor = vec4(color, 1.0);
}
