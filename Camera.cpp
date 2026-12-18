#include "Camera.h"

Camera::Camera()
{
	baseFov = 50.0f;
	fov = targetFov = baseFov;
	aspect = 1280.0f / 800.0f;
	zNear = 0.1f;
	zFar = 1300.0f;
	isOrtho = false;
	upVec = glm::vec3(0, 1, 0);
	followPanOffset = glm::vec3(0.0f);
	shakeTimer = 0.0f;
	shakeAmp = 0.0f;
	shakePhase = 0.0f;
	setMode(VIEW_OVERVIEW);
}

// ---------------------------------------------------------------------
// 观察矩阵（实验3.1）：
//   n = normalize(eye - at)   相机后方向
//   u = normalize(up × n)     相机右方向
//   v = n × u                 相机上方向
//   View = R · T(-eye)
// ---------------------------------------------------------------------
glm::mat4 Camera::lookAt(const glm::vec3& eye, const glm::vec3& at, const glm::vec3& up)
{
	glm::vec3 n = glm::normalize(eye - at);
	glm::vec3 u = glm::normalize(glm::cross(up, n));
	glm::vec3 v = glm::cross(n, u);

	glm::mat4 view(1.0f);
	// glm 为列主序：view[列][行]
	view[0][0] = u.x; view[1][0] = u.y; view[2][0] = u.z;
	view[0][1] = v.x; view[1][1] = v.y; view[2][1] = v.z;
	view[0][2] = n.x; view[1][2] = n.y; view[2][2] = n.z;
	view[3][0] = -glm::dot(u, eye);
	view[3][1] = -glm::dot(v, eye);
	view[3][2] = -glm::dot(n, eye);
	return view;
}

// 透视投影矩阵（实验3.1 Task2）
glm::mat4 Camera::perspective(float fovy, float aspect, float zNear, float zFar)
{
	float top = tan(fovy * (float)M_PI / 180.0f / 2.0f) * zNear;
	float right = top * aspect;
	glm::mat4 c(0.0f);
	c[0][0] = zNear / right;
	c[1][1] = zNear / top;
	c[2][2] = -(zFar + zNear) / (zFar - zNear);
	c[3][2] = -(2.0f * zFar * zNear) / (zFar - zNear);
	c[2][3] = -1.0f;
	return c;
}

// 正交投影矩阵（实验3.1）
glm::mat4 Camera::ortho(float left, float right, float bottom, float top, float zNear, float zFar)
{
	glm::mat4 c(1.0f);
	c[0][0] = 2.0f / (right - left);
	c[1][1] = 2.0f / (top - bottom);
	c[2][2] = -2.0f / (zFar - zNear);
	c[3][0] = -(right + left) / (right - left);
	c[3][1] = -(top + bottom) / (top - bottom);
	c[3][2] = -(zFar + zNear) / (zFar - zNear);
	return c;
}

// ---------------------------------------------------------------------
// 各视角的预设参数
// ---------------------------------------------------------------------
void Camera::setMode(ViewMode m)
{
	mode = m;
	resetCurrent();
}

void Camera::resetCurrent()
{
	switch (mode) {
	case VIEW_OVERVIEW:		// 3 - 全景视角：从东南方高空俯瞰超宏伟魁地奇球场全貌
		target = glm::vec3(0, 8, 0); radius = 175.0f; yaw = 36.0f; pitch = 29.0f; break;
	case VIEW_THIRD_PERSON:	// 2 - 跟随视角：位于巫师身后、可自由拖拽环绕与平移缩放观察任意部位
		followPanOffset = glm::vec3(0.0f); radius = 5.4f; yaw = 0.0f; pitch = 14.0f; break;
	default: break;
	}
	fov = targetFov = baseFov;
}

void Camera::orbit(float dYaw, float dPitch)
{
	if (mode == VIEW_FIRST_PERSON) return;
	yaw += dYaw;
	pitch += dPitch;
	if (pitch >  85.0f) pitch =  85.0f;
	if (pitch < -78.0f) pitch = -78.0f;
}

void Camera::pan(float dx, float dy)
{
	if (mode == VIEW_FIRST_PERSON) return;

	glm::vec3 viewFwd = at - eye;
	if (glm::length(viewFwd) < 1e-4f) {
		float y = glm::radians(yaw);
		viewFwd = glm::vec3(-sinf(y), 0.0f, -cosf(y));
	}
	else {
		viewFwd = glm::normalize(viewFwd);
	}
	glm::vec3 camRight = glm::cross(viewFwd, glm::vec3(0.0f, 1.0f, 0.0f));
	if (glm::length(camRight) < 1e-4f) {
		float y = glm::radians(yaw);
		camRight = glm::vec3(cosf(y), 0.0f, -sinf(y));
	}
	else {
		camRight = glm::normalize(camRight);
	}
	glm::vec3 camUp = glm::normalize(glm::cross(camRight, viewFwd));

	if (mode == VIEW_THIRD_PERSON) {
		followPanOffset += camRight * dx + camUp * dy;
		followPanOffset = glm::clamp(followPanOffset, glm::vec3(-60.0f, -15.0f, -60.0f), glm::vec3(60.0f, 60.0f, 60.0f));
	}
	else {
		float y = glm::radians(yaw);
		glm::vec3 horizFwd(-sinf(y), 0.0f, -cosf(y));
		target += camRight * dx + glm::mix(horizFwd, camUp, 0.35f) * dy;
	}
}

void Camera::zoom(float delta)
{
	if (mode == VIEW_FIRST_PERSON) return;
	float step = delta * glm::clamp(radius * 0.09f, 0.14f, 12.0f);
	radius -= step;
	if (radius < 0.85f) radius = 0.85f;
	if (radius > 420.0f) radius = 420.0f;
}

void Camera::triggerShake(float duration, float amp)
{
	if (duration > shakeTimer) shakeTimer = duration;
	if (amp > shakeAmp) shakeAmp = amp;
}

// 实验3.1 的 U/I/O 键：u/U 旋转角，i/I 仰角，o/O 距离
void Camera::keyboard(int key, int modeBits)
{
	bool shift = (modeBits & GLFW_MOD_SHIFT) != 0;
	if (key == GLFW_KEY_U) orbit(shift ? -5.0f : 5.0f, 0);
	else if (key == GLFW_KEY_I) orbit(0, shift ? -5.0f : 5.0f);
	else if (key == GLFW_KEY_O) zoom(shift ? 1.0f : -1.0f);
}

// ---------------------------------------------------------------------
// 每帧更新 eye / at / up
// ---------------------------------------------------------------------
void Camera::update(float dt, const glm::vec3& wizardPos, float wizardYaw,
					const glm::vec3& headPos, const glm::vec3& forward, const glm::vec3& up,
					bool isRiding)
{
	// 动态 FOV：平滑逼近目标值（指数插值）
	float k = 1.0f - exp(-6.0f * dt);
	fov += (targetFov - fov) * k;

	if (mode == VIEW_FIRST_PERSON) {
		// 1 - 第一视角：相机绑定于巫师头部，严格遵循正交化后的 (forward, up) 以支持完整 360° 前/后滚翻无万向节锁死
		glm::vec3 f = glm::normalize(forward);
		glm::vec3 u = up - f * glm::dot(up, f);
		if (glm::length(u) < 1e-4f) u = glm::vec3(0.0f, 1.0f, 0.0f);
		upVec = glm::normalize(u);

		glm::vec3 shakeOff(0.0f);
		if (shakeTimer > 0.0f) {
			shakeTimer = glm::max(0.0f, shakeTimer - dt);
			shakePhase += dt * 46.0f;
			float decay = glm::clamp(shakeTimer / 0.32f, 0.0f, 1.0f);
			float mag = shakeAmp * decay;
			glm::vec3 right = glm::normalize(glm::cross(f, upVec));
			shakeOff = right * (sinf(shakePhase) * mag) + upVec * (cosf(shakePhase * 1.37f) * mag * 0.75f);
			if (shakeTimer <= 0.0f) shakeAmp = 0.0f;
		}
		eye = headPos + shakeOff;
		at  = headPos + f * 10.0f + shakeOff * 0.5f;
		zNear = 0.05f;
		return;
	}
	zNear = 0.1f;
	upVec = glm::vec3(0, 1, 0);

	glm::vec3 center = target;
	float totalYaw = yaw;
	float effPitch = pitch;
	if (mode == VIEW_THIRD_PERSON) {
		// 2 - 跟随视角：位于巫师身后并叠加自由平移偏移，支持 360° 与上下仰俯自由拉动观察任意位置
		center = wizardPos + glm::vec3(0.0f, isRiding ? 0.55f : 1.08f, 0.0f) + followPanOffset;
		totalYaw = glm::degrees(wizardYaw) + 180.0f + yaw;
		if (isRiding) {
			float aimPitchDeg = glm::degrees(asinf(glm::clamp(forward.y, -0.98f, 0.98f)));
			effPitch = glm::clamp(pitch - aimPitchDeg * 0.72f, -65.0f, 75.0f);
		}
	}
	// 球坐标 → 直角坐标（实验3.1 Task1）
	float p = glm::radians(effPitch), y = glm::radians(totalYaw);
	glm::vec3 offset(radius * cos(p) * sin(y), radius * sin(p), radius * cos(p) * cos(y));
	glm::vec3 desiredEye = center + offset;
	if (mode == VIEW_THIRD_PERSON) {
		// 跟飞/跟随镜头灵敏顺滑响应鼠标拖拽，避免滞后感
		float s = 1.0f - exp(-18.0f * dt);
		eye = eye + (desiredEye - eye) * s;
		if (glm::length(eye - desiredEye) > 30.0f) eye = desiredEye;
	}
	else {
		eye = desiredEye;
	}
	float minEyeY = glm::min(0.12f, wizardPos.y + 0.15f);
	if (eye.y < minEyeY) eye.y = minEyeY;
	at = (mode == VIEW_THIRD_PERSON && isRiding) ? (center + forward * 2.2f) : center;
}

glm::mat4 Camera::getViewMatrix() const
{
	return lookAt(eye, at, upVec);
}

glm::mat4 Camera::getProjectionMatrix() const
{
	if (isOrtho) {
		float s = (mode == VIEW_FIRST_PERSON) ? 6.0f : radius * 0.45f;
		return ortho(-s * aspect, s * aspect, -s, s, -200.0f, zFar);
	}
	return perspective(fov, aspect, zNear, zFar);
}
