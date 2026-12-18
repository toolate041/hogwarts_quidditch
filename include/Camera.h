#ifndef _CAMERA_H_
#define _CAMERA_H_

// =====================================================================
// Camera：相机类（参考实验3.1 相机定位和投影）
// 支持三种预设视角：
//   1 第一视角（骑扫帚时绑定在巫师眼睛处，正下方可见扫帚柄参照，支持动态 FOV）
//   2 跟随视角（第三人称跟飞视角，骑乘时跟随鼠标视线方向上下左右飞行）
//   3 全景视角（高空环绕俯瞰，鼠标拖拽旋转 / 滚轮缩放 / 右键平移）
// =====================================================================

#include "Angel.h"

enum ViewMode {
	VIEW_FIRST_PERSON = 1,	// 1 - 第一视角
	VIEW_THIRD_PERSON = 2,	// 2 - 跟随视角
	VIEW_OVERVIEW     = 3	// 3 - 全景视角
};

class Camera
{
public:
	Camera();

	// 自行实现的观察矩阵与投影矩阵（与实验3.1 推导一致，返回 glm 列主序矩阵）
	static glm::mat4 lookAt(const glm::vec3& eye, const glm::vec3& at, const glm::vec3& up);
	static glm::mat4 perspective(float fovy, float aspect, float zNear, float zFar);
	static glm::mat4 ortho(float left, float right, float bottom, float top, float zNear, float zFar);

	// 根据当前模式计算 eye / at / up（第一、跟随视角需要传入巫师的位姿与是否正在骑乘）
	void update(float dt, const glm::vec3& wizardPos, float wizardYaw,
				const glm::vec3& headPos, const glm::vec3& forward, const glm::vec3& up,
				bool isRiding = false);

	glm::mat4 getViewMatrix() const;
	glm::mat4 getProjectionMatrix() const;

	// 切换视角模式，并载入该模式的预设参数
	void setMode(ViewMode m);
	void resetCurrent();

	// 交互：鼠标拖拽环绕、右键平移、滚轮缩放与受击轻震
	void orbit(float dYaw, float dPitch);
	void pan(float dx, float dy);
	void zoom(float delta);
	void triggerShake(float duration, float amp);

	// 课内实验3.1 的 U/I/O 键位
	void keyboard(int key, int mode);

	ViewMode mode;
	glm::vec3 eye, at, upVec;

	// 环绕相机参数（模式 1/2/3 使用）
	glm::vec3 target;			// 全景环绕中心
	glm::vec3 followPanOffset;	// 第三视角自由平移观察偏移（按 R 复位）
	float radius;				// 相机与中心的距离
	float yaw;				// 水平方位角（度）
	float pitch;			// 俯仰角（度）

	// 受击轻微镜头震动参数
	float shakeTimer;
	float shakeAmp;
	float shakePhase;

	// 投影参数
	float fov;				// 当前视场角（第一人称冲刺时会被动态拉大）
	float baseFov;			// 默认视场角
	float targetFov;		// 动态 FOV 的目标值
	float aspect;
	float zNear, zFar;
	bool  isOrtho;			// P 键：透视 / 正交切换
};

#endif
