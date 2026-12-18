#version 330 core

// =====================================================================
// 第一人称风痕片元着色器：输出带透明度的浅银蓝色，配合 Alpha 混合
// =====================================================================

in float alpha;
out vec4 fColor;

uniform vec3 windColor;
uniform float intensity;	// 整体强度（随飞行速度增大）

void main()
{
	fColor = vec4(windColor, alpha * intensity);
}
