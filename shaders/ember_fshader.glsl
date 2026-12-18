#version 330 core
// 圆形柔边发光火星/魔法光尘片元着色器
in float alpha;
in vec3  pColor;
out vec4 fColor;

void main()
{
	vec2 d = gl_PointCoord - 0.5;
	float r2 = dot(d, d);
	if (r2 > 0.25) discard;
	float soft = exp(-r2 * 14.0);
	fColor = vec4(pColor * soft, alpha * soft);
}
