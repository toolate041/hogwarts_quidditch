#ifndef _WIND_EFFECT_H_
#define _WIND_EFFECT_H_

// =====================================================================
// WindEffect：第一人称高速飞行风痕特效
//   - 在相机坐标系中维护若干条“风痕”粒子，粒子从远处向镜头后方高速掠过
//   - 每条风痕绘制为一个细长四边形，头部亮、尾部渐隐（Alpha 混合）
//   - 只有在【第一人称视角】且【速度超过阈值】时才会被更新和绘制，
//     其他视角下完全不可见
// =====================================================================

#include "Angel.h"
#include <vector>

class WindEffect
{
public:
	WindEffect();

	void init(const std::string& vshader, const std::string& fshader);

	// active：是否满足显示条件；speed：当前飞行速度；dt：帧间隔
	void update(float dt, bool active, float speed, float triggerSpeed, float maxSpeed);
	void draw(const glm::mat4& projection);
	void clean();

	// 当前特效强度（0 = 不可见），渐入渐出，避免风痕突然出现/消失
	float getIntensity() const { return intensity; }

private:
	struct Streak {
		float angle;	// 风痕在画面中的方位角
		float radius;	// 距离视线中心轴的距离
		float z;		// 观察空间深度（负值在镜头前方）
		float length;	// 风痕长度
		float width;	// 风痕宽度
		float speedMul;	// 个体速度差异
	};

	void respawn(Streak& s, bool randomDepth);
	static float rand01();

	std::vector<Streak> streaks;
	GLuint program, vao, vbo;
	GLint projLoc, colorLoc, intensityLoc;
	float intensity;
	float currentSpeed;
};

#endif
