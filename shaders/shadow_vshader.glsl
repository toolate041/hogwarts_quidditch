#version 330 core
// 实时方向光深度阴影贴图顶点着色器（2048x2048 Shadow Map + 骨骼蒙皮）
layout(location = 0) in vec3 vPosition;
layout(location = 3) in ivec4 vBoneIds;
layout(location = 4) in vec4 vBoneWeights;

uniform mat4 model;
uniform mat4 lightSpaceMatrix;
uniform int  useSkinning;
uniform mat4 boneMatrices[16];

void main()
{
	vec3 pos = vPosition;
	if (useSkinning == 1) {
		mat4 skinMat = boneMatrices[clamp(vBoneIds.x, 0, 15)] * vBoneWeights.x
					 + boneMatrices[clamp(vBoneIds.y, 0, 15)] * vBoneWeights.y
					 + boneMatrices[clamp(vBoneIds.z, 0, 15)] * vBoneWeights.z
					 + boneMatrices[clamp(vBoneIds.w, 0, 15)] * vBoneWeights.w;
		pos = (skinMat * vec4(pos, 1.0)).xyz;
	}
	gl_Position = lightSpaceMatrix * model * vec4(pos, 1.0);
}
