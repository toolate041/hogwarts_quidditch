#version 330 core
// =====================================================================
// 霍格沃茨魔法特效（飞来咒蓝白闪光 / 扭曲光带 / 白色牵引丝 / 动态火花）顶点着色器
// =====================================================================
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aUV;
layout(location = 2) in vec4 aColor;
layout(location = 3) in vec2 aParams;	// x = 特效模式 (0光晕 1冲击波 2光带/闪电/牵引丝 3火花), y = UV滚动速率

uniform mat4 view;
uniform mat4 projection;

out vec2 vUV;
out vec4 vColor;
out vec2 vParams;

void main()
{
	vUV     = aUV;
	vColor  = aColor;
	vParams = aParams;
	gl_Position = projection * view * vec4(aPos, 1.0);
}
