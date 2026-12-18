#version 330 core
// =====================================================================
// 主场景写实 PBR 顶点着色器（支持 2048x2048 Shadow Map + 学院旗帜温和随风飘动）
// =====================================================================
layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec3 vNormal;
layout(location = 2) in vec2 vTexture;
layout(location = 3) in ivec4 vBoneIds;
layout(location = 4) in vec4 vBoneWeights;

out vec3 wp;
out vec3 normal;
out vec2 texCoord;
out vec4 lightSpacePos;

uniform mat4  model;
uniform mat3  normalMatrix;
uniform mat4  view;
uniform mat4  projection;
uniform mat4  lightSpaceMatrix;
uniform vec2  uvScale;
uniform float uTime;
uniform int   isFlag;
uniform int   useSkinning;
uniform mat4  boneMatrices[16];

void main()
{
	vec3 pos = vPosition;
	vec3 nrm = vNormal;

	if (useSkinning == 1) {
		mat4 skinMat = boneMatrices[clamp(vBoneIds.x, 0, 15)] * vBoneWeights.x
					 + boneMatrices[clamp(vBoneIds.y, 0, 15)] * vBoneWeights.y
					 + boneMatrices[clamp(vBoneIds.z, 0, 15)] * vBoneWeights.z
					 + boneMatrices[clamp(vBoneIds.w, 0, 15)] * vBoneWeights.w;
		pos = (skinMat * vec4(pos, 1.0)).xyz;
		nrm = normalize(mat3(skinMat) * nrm);
	}

	// 学院旗帜温和自然随风飘动（旗杆根部 x=0 牢牢固定，旗面随微风轻柔波动，不夸张）
	if (isFlag == 1) {
		float pin = smoothstep(0.0, 0.22, pos.x);
		float phase1 = pos.x * 5.0 - uTime * 2.8 + pos.y * 1.4;
		float phase2 = pos.x * 8.5 - uTime * 4.1 - pos.y * 1.8;
		float amp = pin * (0.35 + 0.65 * pos.x);
		pos.z += (sin(phase1) * 0.052 + sin(phase2) * 0.016) * amp;
		pos.y += cos(phase1 * 0.85) * 0.014 * amp;

		// 同步微调法线让飘动旗面呈现真实布料明暗褶皱
		float dZdx = (cos(phase1) * 5.0 * 0.052 + cos(phase2) * 8.5 * 0.016) * amp;
		nrm = normalize(vec3(-dZdx * sign(nrm.z), nrm.y, nrm.z));
	}
	else if (isFlag == 2) {
		// 中世纪火把柔和摇曳活火（低频小幅自然轻摆，底座牢牢锚固）
		float seed = dot(model[3].xyz, vec3(0.37, 0.71, 0.53));
		float h = clamp(vTexture.y, 0.0, 1.0);
		float swayMask = smoothstep(0.08, 0.96, h);
		pos.x += (sin(uTime * 2.6 + seed + h * 3.8) * 0.042 + sin(uTime * 4.4 + seed * 1.9 - h * 5.2) * 0.016) * swayMask;
		pos.z += (cos(uTime * 2.4 + seed * 1.4 + h * 3.5) * 0.036 + cos(uTime * 4.1 - seed * 1.3 + h * 4.8) * 0.014) * swayMask;
		pos.y *= (1.0 + 0.038 * sin(uTime * 2.9 + seed * 1.3) + 0.016 * cos(uTime * 5.0 + seed));
		pos.xz *= (1.0 + 0.028 * sin(uTime * 3.4 + seed + h * 4.0) * swayMask);
	}
	else if (isFlag == 3) {
		// 塔间三角小彩旗串：顶部挂绳端 (vTexture.y=0) 锚固，底端旗尖随高空风柔和轻摆
		vec3 refP = (dot(model[3].xyz, model[3].xyz) > 1e-4) ? model[3].xyz : pos;
		float seed = dot(refP, vec3(0.41, 0.23, 0.59));
		float tip = smoothstep(0.05, 0.95, vTexture.y);
		pos.z += (sin(uTime * 3.6 + seed + vTexture.x * 2.4) * 0.085
				+ cos(uTime * 6.1 - seed * 1.3 + vTexture.y * 3.2) * 0.025) * tip;
		pos.x += sin(uTime * 2.8 + seed * 0.7) * 0.022 * tip;
	}
	else if (isFlag == 4) {
		// 球场边与高地小草叶簇：根部 (vTexture.y=0) 扎地，叶尖随轻风摇曳
		vec3 refP = (dot(model[3].xyz, model[3].xyz) > 1e-4) ? model[3].xyz : pos;
		float seed = dot(refP, vec3(0.31, 0.17, 0.47));
		float tip = smoothstep(0.08, 1.0, vTexture.y);
		float gust = sin(uTime * 2.4 + seed) * 0.065 + cos(uTime * 4.7 + seed * 1.6 + pos.x * 3.0) * 0.020;
		pos.x += gust * tip * tip;
		pos.z += sin(uTime * 2.1 + seed * 1.3) * 0.045 * tip * tip;
	}
	else if (isFlag == 5) {
		// 场外乔木枝叶羽片簇：外梢叶尖随苏格兰高地风轻颤，近干处保持稳固附着枝桠
		float seed = dot(model[3].xyz, vec3(0.19, 0.43, 0.29));
		float rad = clamp(length(pos.xz) / 2.8, 0.0, 1.0);
		float rustle = (sin(uTime * 1.85 + seed + pos.y * 0.7) * 0.055
					  + cos(uTime * 3.9 + pos.x * 1.6 + seed) * 0.022) * rad;
		pos.x += rustle;
		pos.z += cos(uTime * 1.6 + seed * 1.4 + pos.y * 0.5) * 0.042 * rad;
	}

	vec4 worldPos = model * vec4(pos, 1.0);
	wp = worldPos.xyz;
	normal = normalMatrix * nrm;
	texCoord = vTexture * uvScale;
	lightSpacePos = lightSpaceMatrix * worldPos;
	gl_Position = projection * view * worldPos;
}
