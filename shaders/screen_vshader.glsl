#version 330 core
// 全屏三角形顶点着色器（天空穹顶与 HDR 后处理共用，无需顶点缓冲）
out vec2 uv;

void main()
{
	vec2 pos = vec2((gl_VertexID == 1) ? 3.0 : -1.0, (gl_VertexID == 2) ? 3.0 : -1.0);
	uv = pos * 0.5 + 0.5;
	gl_Position = vec4(pos, 1.0, 1.0);
}
