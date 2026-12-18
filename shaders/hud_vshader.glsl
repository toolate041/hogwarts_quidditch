#version 330 core
// 屏幕空间 2D HUD 顶点着色器（像素坐标映射至 NDC [-1, 1]）
layout(location = 0) in vec2 vPos;	// [0, 1] 单位矩形顶点
layout(location = 1) in vec2 vUv;

out vec2 uv;

// rect = (leftPx, topPx, widthPx, heightPx)，screenSize = (winW, winH)
uniform vec4 rect;
uniform vec2 screenSize;

void main()
{
	vec2 px = rect.xy + vPos * rect.zw;
	vec2 ndc = vec2((px.x / screenSize.x) * 2.0 - 1.0,
					1.0 - (px.y / screenSize.y) * 2.0);
	gl_Position = vec4(ndc, 0.0, 1.0);
	uv = vUv;
}
