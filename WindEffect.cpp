#include "WindEffect.h"
#include <cstdlib>

static const int NUM_STREAKS = 64;		// 风痕数量

WindEffect::WindEffect() : program(0), vao(0), vbo(0), intensity(0.0f), currentSpeed(0.0f) {}

float WindEffect::rand01() { return (float)rand() / (float)RAND_MAX; }

// 重新生成一条风痕：放在镜头前方远处，并保证离画面中心有一定距离，不遮挡前方视线
void WindEffect::respawn(Streak& s, bool randomDepth)
{
	s.angle = rand01() * 2.0f * (float)M_PI;
	s.radius = 0.9f + rand01() * 2.2f;
	s.z = randomDepth ? -(1.0f + rand01() * 16.0f) : -(10.0f + rand01() * 8.0f);
	s.length = 0.8f + rand01() * 1.6f;
	s.width = 0.008f + rand01() * 0.014f;
	s.speedMul = 0.8f + rand01() * 0.6f;
}

void WindEffect::init(const std::string& vshader, const std::string& fshader)
{
	program = InitShader(vshader.c_str(), fshader.c_str());
	projLoc = glGetUniformLocation(program, "projection");
	colorLoc = glGetUniformLocation(program, "windColor");
	intensityLoc = glGetUniformLocation(program, "intensity");

	streaks.resize(NUM_STREAKS);
	for (size_t i = 0; i < streaks.size(); i++) respawn(streaks[i], true);

	// 动态顶点缓冲：每条风痕 2 个三角形 × 3 个顶点，每个顶点 4 个 float（xyz + alpha）
	glGenVertexArrays(1, &vao);
	glBindVertexArray(vao);
	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, NUM_STREAKS * 6 * 4 * sizeof(float), NULL, GL_DYNAMIC_DRAW);
	GLint pLoc = glGetAttribLocation(program, "vPosition");
	glEnableVertexAttribArray(pLoc);
	glVertexAttribPointer(pLoc, 3, GL_FLOAT, GL_FALSE, 4 * sizeof(float), BUFFER_OFFSET(0));
	GLint aLoc = glGetAttribLocation(program, "vAlpha");
	glEnableVertexAttribArray(aLoc);
	glVertexAttribPointer(aLoc, 1, GL_FLOAT, GL_FALSE, 4 * sizeof(float), BUFFER_OFFSET(3 * sizeof(float)));
	glBindVertexArray(0);
}

void WindEffect::update(float dt, bool active, float speed, float triggerSpeed, float maxSpeed)
{
	// 目标强度：速度越接近最大速度，风痕越明显
	float target = 0.0f;
	if (active && speed >= triggerSpeed) {
		float t = (speed - triggerSpeed) / (maxSpeed - triggerSpeed);
		if (t > 1.0f) t = 1.0f;
		target = 0.45f + 0.55f * t;
	}
	// 渐入渐出
	float k = 1.0f - exp(-5.0f * dt);
	intensity += (target - intensity) * k;
	currentSpeed = speed;
	if (intensity < 0.01f) return;

	// 风痕沿 +Z 方向（朝镜头后方）移动，速度正比于飞行速度
	for (size_t i = 0; i < streaks.size(); i++) {
		Streak& s = streaks[i];
		s.z += speed * 2.2f * s.speedMul * dt;
		if (s.z - s.length > -0.15f) respawn(s, false);	// 掠过镜头后在前方重新生成
	}
}

void WindEffect::draw(const glm::mat4& projection)
{
	if (intensity < 0.01f) return;

	std::vector<float> data;
	data.reserve(streaks.size() * 6 * 4);
	for (size_t i = 0; i < streaks.size(); i++) {
		const Streak& s = streaks[i];
		// 风痕在画面中的位置（椭圆分布，适配宽屏）
		float cx = cos(s.angle) * s.radius * 1.3f;
		float cy = sin(s.angle) * s.radius * 0.8f;
		// 切向方向：四边形沿深度方向拉长，沿切向展开宽度，从镜头看过去近似正对
		float tx = -sin(s.angle) * s.width, ty = cos(s.angle) * s.width;
		float zHead = s.z;				// 靠近镜头的一端（亮）
		float zTail = s.z - s.length * (0.6f + currentSpeed * 0.06f);	// 远端（透明），速度越快风痕越长
		// 远处淡入：刚生成的风痕从透明逐渐变亮
		float fade = glm::clamp((18.0f + zHead) / 6.0f, 0.0f, 1.0f);
		float aHead = 0.85f * fade, aTail = 0.0f;

		float v[6][4] = {
			{ cx - tx, cy - ty, zHead, aHead }, { cx + tx, cy + ty, zHead, aHead }, { cx + tx, cy + ty, zTail, aTail },
			{ cx - tx, cy - ty, zHead, aHead }, { cx + tx, cy + ty, zTail, aTail }, { cx - tx, cy - ty, zTail, aTail } };
		for (int a = 0; a < 6; a++)
			for (int b = 0; b < 4; b++) data.push_back(v[a][b]);
	}

	glUseProgram(program);
	glUniformMatrix4fv(projLoc, 1, GL_FALSE, &projection[0][0]);
	// 魔幻银青星辉风痕颜色
	glUniform3f(colorLoc, 0.78f, 0.90f, 1.0f);
	glUniform1f(intensityLoc, intensity);

	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferSubData(GL_ARRAY_BUFFER, 0, data.size() * sizeof(float), data.data());

	// 风痕作为镜头前的叠加层：关闭深度测试，开启加法式 Alpha 混合（越叠越亮，像高速气流）
	glDisable(GL_DEPTH_TEST);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE);
	glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(streaks.size() * 6));
	glDisable(GL_BLEND);
	glEnable(GL_DEPTH_TEST);
	glBindVertexArray(0);
}

void WindEffect::clean()
{
	if (vbo) glDeleteBuffers(1, &vbo);
	if (vao) glDeleteVertexArrays(1, &vao);
	if (program) glDeleteProgram(program);
	vao = vbo = program = 0;
}
