#version 330 core
// 霍格沃茨魔法羊皮纸风格 HUD 片元着色器
in vec2 uv;
out vec4 fColor;

uniform sampler2D hudTex;
uniform float alphaMul;

void main()
{
	vec4 c = texture(hudTex, uv);
	fColor = vec4(c.rgb, c.a * alphaMul);
}
