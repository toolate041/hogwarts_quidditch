#version 330 core
// 空中漂浮魔法火星 / 光尘粒子顶点着色器
layout(location = 0) in vec3 vPosition;
layout(location = 1) in float vPhase;

out float alpha;
out vec3  pColor;

uniform mat4  view;
uniform mat4  projection;
uniform float time;
uniform int   isNight;

void main()
{
	// 火星/魔法光尘缓慢上升与微风飘荡
	vec3 p = vPosition;
	float cycle = fract(vPhase + time * 0.045);
	p.y += cycle * 11.0;
	p.x += sin(time * 0.9 + vPhase * 19.0) * 1.4;
	p.z += cos(time * 0.7 + vPhase * 13.0) * 1.4;

	vec4 viewPos = view * vec4(p, 1.0);
	gl_Position = projection * viewPos;
	float dist = max(-viewPos.z, 1.0);
	gl_PointSize = clamp(160.0 / dist, 1.5, 9.0);

	float fade = sin(cycle * 3.14159265) * (0.65 + 0.35 * sin(time * 4.5 + vPhase * 37.0));
	alpha = fade * (isNight == 1 ? 0.95 : 0.65);
	pColor = mix(vec3(2.2, 1.25, 0.35), vec3(1.1, 1.65, 2.2), step(0.72, fract(vPhase * 7.3)));
}
