#version 330 core

// =====================================================================
// 第一人称风痕顶点着色器
// 风痕顶点直接在“相机坐标系(观察空间)”中给出，因此只需乘投影矩阵，
// 风痕始终跟随镜头，只会出现在第一人称画面中
// =====================================================================

in vec3 vPosition;	// 观察空间坐标
in float vAlpha;	// 顶点透明度（风痕头部较亮，尾部渐隐）

out float alpha;

uniform mat4 projection;

void main()
{
	gl_Position = projection * vec4(vPosition, 1.0);
	alpha = vAlpha;
}
