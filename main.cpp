// =====================================================================
// 计算机图形学期末大作业：霍格沃茨魔法学校 · 魁地奇球场虚拟场景（电影级写实版）
//   - 场景与层级建模：起伏高地山谷、12 座中世纪木石四学院高塔(4层)、中央解说席塔、
//     弧形木石阶梯看台、东西双哥特拱门、悬崖霍格沃茨城堡、写实 5 层巫师、4 层金色飞贼
//   - 写实渲染管线：2048x2048 PCF 实时阴影贴图 + 全屏程序化高地云海天穹 + Cook-Torrance PBR
//     + 城堡烛光拱窗 + 深度 SSAO + 多级 Mipmap 泛光 Bloom + ACES 电影色调映射 + 魔法火星粒子
//   - 交互控制：地面步行 + F 靠近骑乘光轮 2000 飞行 + G 飞来咒 + J/K 旋转 + [/] 缩放
//     + 4 预设视角 + 严格第一人称骑乘高速风痕与动态 FOV + L 黄昏/星夜切换 + F11 全屏
// =====================================================================

#include "Angel.h"
#include "Camera.h"
#include "SceneRenderer.h"
#include "QuidditchScene.h"
#include "WindEffect.h"
#include "MagicHud.h"

#include <iostream>
#include <cstdlib>
#include <ctime>

#ifdef _WIN32
#include <windows.h>
#endif

// 程序窗口标题（提交前如需按作业规范改为 "学号_姓名_期末大作业"，修改此处即可）
#define WINDOW_TITLE "期末大作业"

static int WIN_WIDTH  = 1280;
static int WIN_HEIGHT = 800;

static Camera         camera;
static SceneRenderer  renderer;
static QuidditchScene scene;
static WindEffect     windEffect;
static MagicHud       magicHud;

// 鼠标与全屏状态
static bool   leftDragging   = false;
static bool   rightDragging  = false;
static bool   cursorCaptured = false;
static bool   cursorReleased = false;
static bool   firstMouseMove = true;
static double lastMouseX     = 0.0;
static double lastMouseY     = 0.0;
static bool   isFullscreen   = false;
static int    savedWinX = 100, savedWinY = 100, savedWinW = 1280, savedWinH = 800;
static ViewMode preMountView = VIEW_OVERVIEW;

static double pendingSteerDX = 0.0;
static double pendingSteerDY = 0.0;
static bool   staticShadowDirty = true;
static bool   hadDynamicShadow  = false;
static int    lastShadowSkyMode = -1;
static glm::vec3 lastShadowSunDir(0.0f);
static double lastHudSpeedTime  = -1.0;
static int    cachedHudSpeedInt = 0;

static bool needsMouseSteerCapture()
{
	return (camera.mode == VIEW_FIRST_PERSON) || (camera.mode == VIEW_THIRD_PERSON && scene.getWizard().isRiding);
}

static void updateCursorCapture(GLFWwindow* window)
{
	bool wantCapture = needsMouseSteerCapture() && !cursorReleased;
	if (wantCapture != cursorCaptured) {
		cursorCaptured = wantCapture;
		glfwSetInputMode(window, GLFW_CURSOR, cursorCaptured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
#ifdef GLFW_RAW_MOUSE_MOTION
		if (glfwRawMouseMotionSupported()) {
			glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, cursorCaptured ? GLFW_TRUE : GLFW_FALSE);
		}
#endif
		firstMouseMove = true;
		pendingSteerDX = 0.0;
		pendingSteerDY = 0.0;
	}
}

static void printHelp()
{
	std::cout << "\n================================================================" << std::endl;
	std::cout << "  霍格沃茨魔法学校 · 魁地奇球场（电影级写实版）操作说明" << std::endl;
	std::cout << "================================================================" << std::endl;
	std::cout << "[视角浏览]" << std::endl;
	std::cout << "  鼠标左键拖拽       : 任意角度环绕旋转观察场景" << std::endl;
	std::cout << "  鼠标滚轮           : 拉近 / 拉远相机距离" << std::endl;
	std::cout << "  鼠标右键拖拽/方向键 : 平移观察焦点" << std::endl;
	std::cout << "  1 / 2 / 3          : 1-第一视角(飞行) | 2-跟随视角(步行/跟飞) | 3-全景视角(仅步行)" << std::endl;
	std::cout << "  U/I/O (Shift反向)  : 兼容实验3.1 相机旋转 / 仰角 / 缩放" << std::endl;
	std::cout << "  P / R / F11        : 透视与正交切换 / 落地复位视角(飞行中R=前滚翻) / 切换全屏" << std::endl;
	std::cout << std::endl;
	std::cout << "[对象1：巫师步行与骑光轮 2000 飞行]" << std::endl;
	std::cout << "  W / S              : 向前走(飞) / 后退" << std::endl;
	std::cout << "  A / D              : 步行转向 / 飞行时左右侧飞（鼠标控向）" << std::endl;
	std::cout << "  F                  : 【交互】靠近扫帚光环按 F 骑上扫帚起飞（支持 1-第一 / 2-跟飞视角）；再按 F 降落" << std::endl;
	std::cout << "  R / Q              : 骑扫帚第一视角时向前滚翻 360° (R) / 向后滚翻 360° (Q)" << std::endl;
	std::cout << "  Space / C          : 骑扫帚时向上爬升 / 向下俯冲" << std::endl;
	std::cout << "  按住 E             : 步行加快步伐 / 骑扫帚时高速冲刺（疾风特效+动态FOV+柔和风声）" << std::endl;
	std::cout << "  鼠标左键 / V       : 挥动魔杖发射蓝白飞来咒，将金色飞贼拉至面前" << std::endl;
	std::cout << "  X                  : 【演示键】自动抓获或放飞金色飞贼" << std::endl;
	std::cout << std::endl;
	std::cout << "[对象2：光轮 2000 飞天扫帚独立交互]" << std::endl;
	std::cout << "  G                  : 施展“飞来咒”召唤扫帚沿弧线飞到巫师面前" << std::endl;
	std::cout << "  J / K              : 旋转停靠在地面上的飞天扫帚" << std::endl;
	std::cout << "  [ / ]              : 缩小 / 放大飞天扫帚尺寸" << std::endl;
	std::cout << std::endl;
	std::cout << "[大气光照与系统]" << std::endl;
	std::cout << "  Tab                : 地面步行时切换主角【赫敏】/【哈利·波特】/【罗恩·韦斯莱】" << std::endl;
	std::cout << "  L                  : 循环切换三种天气场景【晴朗白昼】/【魔幻黄昏】/【深邃星夜】" << std::endl;
	std::cout << "  T / Y              : 黄昏模式下调节夕阳方位与高度（实时联动云霞与 3D 阴影）" << std::endl;
	std::cout << "  H / ESC            : 显示帮助 / 退出程序" << std::endl;
	std::cout << "================================================================\n" << std::endl;
}

static void toggleFullscreen(GLFWwindow* window)
{
	isFullscreen = !isFullscreen;
	if (isFullscreen) {
		glfwGetWindowPos(window, &savedWinX, &savedWinY);
		glfwGetWindowSize(window, &savedWinW, &savedWinH);
		GLFWmonitor* mon = glfwGetPrimaryMonitor();
		const GLFWvidmode* mode = glfwGetVideoMode(mon);
		glfwSetWindowMonitor(window, mon, 0, 0, mode->width, mode->height, mode->refreshRate);
	}
	else {
		glfwSetWindowMonitor(window, NULL, savedWinX, savedWinY, savedWinW, savedWinH, 0);
	}
}

static void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
	if (width <= 0 || height <= 0) return;
	WIN_WIDTH = width;
	WIN_HEIGHT = height;
	camera.aspect = (float)width / (float)height;
	renderer.resize(width, height);
}

static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	if (action != GLFW_PRESS && action != GLFW_REPEAT) return;

	if (action == GLFW_PRESS) {
		switch (key) {
		case GLFW_KEY_ESCAPE:
			glfwSetWindowShouldClose(window, GL_TRUE);
			return;
		case GLFW_KEY_H:
			magicHud.toggleVisible();
			std::cout << "[面板] 左上角操控提示已" << (magicHud.isVisible() ? "显示" : "隐藏") << std::endl;
			printHelp();
			return;
		case GLFW_KEY_F11:
			toggleFullscreen(window);
			return;
		case GLFW_KEY_1:
			camera.setMode(VIEW_FIRST_PERSON);
			cursorReleased = false;
			updateCursorCapture(window);
			std::cout << "[视角] 1 - 第一视角（移动鼠标自由控向，按 Alt 释放鼠标指针）" << std::endl;
			return;
		case GLFW_KEY_2:
			camera.setMode(VIEW_THIRD_PERSON);
			cursorReleased = false;
			updateCursorCapture(window);
			if (scene.getWizard().isRiding) {
				std::cout << "[视角] 2 - 跟随视角（跟飞模式：鼠标控向、左键施法，按 Alt 释放鼠标可360°环绕）" << std::endl;
			}
			else {
				std::cout << "[视角] 2 - 跟随视角" << std::endl;
			}
			return;
		case GLFW_KEY_3:
			if (scene.getWizard().isRiding) {
				std::cout << "[视角] 骑扫帚飞行状态仅支持 1 - 第一视角！" << std::endl;
				return;
			}
			camera.setMode(VIEW_OVERVIEW);
			cursorReleased = false;
			updateCursorCapture(window);
			std::cout << "[视角] 3 - 全景视角（鼠标拖拽旋转 / 滚轮缩放 / 右键平移）" << std::endl;
			return;
		case GLFW_KEY_LEFT_ALT:
		case GLFW_KEY_RIGHT_ALT:
			if (needsMouseSteerCapture()) {
				cursorReleased = !cursorReleased;
				updateCursorCapture(window);
				std::cout << "[鼠标] 指针已" << (cursorReleased ? "释放（点击画面可重新锁定）" : "锁定") << std::endl;
			}
			return;
		case GLFW_KEY_F:
		{
			bool wasRiding = scene.getWizard().isRiding;
			scene.tryToggleMountBroom();
			bool nowRiding = scene.getWizard().isRiding;
			if (!wasRiding && nowRiding) {
				// 骑上扫帚瞬间强制切入 1-第一视角（飞行唯一视角）并锁定鼠标控向
				preMountView = camera.mode;
				camera.setMode(VIEW_FIRST_PERSON);
				cursorReleased = false;
				updateCursorCapture(window);
			}
			else if (wasRiding && !nowRiding) {
				ViewMode restore = (preMountView == VIEW_FIRST_PERSON) ? VIEW_THIRD_PERSON : preMountView;
				camera.setMode(restore);
				cursorReleased = false;
				updateCursorCapture(window);
			}
			return;
		}
		case GLFW_KEY_G:
			scene.summonBroom();
			return;
		case GLFW_KEY_V:
			scene.castAccioSnitch(camera.mode);
			return;
		case GLFW_KEY_R:
			if (scene.getWizard().isRiding) {
				if (camera.mode == VIEW_FIRST_PERSON) {
					scene.triggerBroomFlip(+1);
				}
			}
			else {
				camera.resetCurrent();
				std::cout << "[视角] 已复位当前相机参数" << std::endl;
			}
			return;
		case GLFW_KEY_Q:
			if (scene.getWizard().isRiding && camera.mode == VIEW_FIRST_PERSON) {
				scene.triggerBroomFlip(-1);
			}
			return;
		case GLFW_KEY_X:
			scene.toggleDemoCatchSnitch();
			return;
		case GLFW_KEY_L:
			scene.toggleDayNight();
			return;
		case GLFW_KEY_TAB:
			if (scene.getWizard().isRiding) {
				std::cout << "[主角切换] 飞行中不能切换人物，请先按 F 降落地面后再按 Tab 切换！" << std::endl;
				return;
			}
			scene.cycleHeroCharacter();
			return;
		case GLFW_KEY_P:
			camera.isOrtho = !camera.isOrtho;
			std::cout << "[投影] 切换为：" << (camera.isOrtho ? "正交投影" : "透视投影") << std::endl;
			return;
		default:
			break;
		}
	}

	camera.keyboard(key, mods);
}

static void mouse_button_callback(GLFWwindow* window, int button, int action, int mods)
{
	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
		if (needsMouseSteerCapture() && cursorReleased) {
			if (camera.mode == VIEW_FIRST_PERSON) {
				cursorReleased = false;
				updateCursorCapture(window);
				return;
			}
		}
		if (scene.getWizard().isRiding && cursorCaptured) {
			scene.castAccioSnitch(camera.mode);
			return;
		}
	}
	if (button == GLFW_MOUSE_BUTTON_LEFT)  leftDragging  = (action == GLFW_PRESS);
	if (button == GLFW_MOUSE_BUTTON_RIGHT || button == GLFW_MOUSE_BUTTON_MIDDLE) {
		rightDragging = (action == GLFW_PRESS);
	}
	glfwGetCursorPos(window, &lastMouseX, &lastMouseY);
	firstMouseMove = false;
}

static void cursor_pos_callback(GLFWwindow* window, double xpos, double ypos)
{
	if (firstMouseMove) {
		lastMouseX = xpos;
		lastMouseY = ypos;
		firstMouseMove = false;
		return;
	}
	double dx = xpos - lastMouseX;
	double dy = ypos - lastMouseY;
	lastMouseX = xpos;
	lastMouseY = ypos;

	// 第一视角 或 跟随视角骑扫帚锁定指针时：先累计并限幅原始鼠标位移，在主循环平滑应用
	if (cursorCaptured && needsMouseSteerCapture()) {
		pendingSteerDX += glm::clamp(dx, -180.0, 180.0);
		pendingSteerDY += glm::clamp(dy, -180.0, 180.0);
		return;
	}

	if (leftDragging) {
		camera.orbit((float)(-dx * 0.35), (float)(dy * 0.30));
	}
	else if (rightDragging) {
		float panScale = glm::max(0.0020f, camera.radius * 0.0018f);
		camera.pan((float)(-dx * panScale), (float)(dy * panScale));
	}
}

static void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
	camera.zoom((float)yoffset);
}

static ControlInput pollContinuousInput(GLFWwindow* window, float dt)
{
	ControlInput in = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, false, false };

	if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) in.forward += 1.0f;
	if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) in.forward -= 1.0f;
	if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) in.turn    += 1.0f;
	if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) in.turn    -= 1.0f;
	if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) in.vertical += 1.0f;
	if (glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS)     in.vertical -= 1.0f;

	if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS) in.broomRot += 1.0f;
	if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS) in.broomRot -= 1.0f;
	if (glfwGetKey(window, GLFW_KEY_RIGHT_BRACKET) == GLFW_PRESS) in.broomScale += 1.0f;
	if (glfwGetKey(window, GLFW_KEY_LEFT_BRACKET)  == GLFW_PRESS) in.broomScale -= 1.0f;

	if (glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS) in.sunAdj += 1.0f;
	if (glfwGetKey(window, GLFW_KEY_Y) == GLFW_PRESS) in.sunAdj -= 1.0f;

	// 第一视角 或 跟随视角骑扫帚开启鼠标控向
	in.sprint = (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS);
	in.mouseSteer = (camera.mode == VIEW_FIRST_PERSON) || (camera.mode == VIEW_THIRD_PERSON && scene.getWizard().isRiding);

	float panSpd = 38.0f * dt;
	if (glfwGetKey(window, GLFW_KEY_LEFT)  == GLFW_PRESS) camera.pan(-panSpd, 0.0f);
	if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) camera.pan( panSpd, 0.0f);
	if (glfwGetKey(window, GLFW_KEY_UP)    == GLFW_PRESS) camera.pan(0.0f,  panSpd);
	if (glfwGetKey(window, GLFW_KEY_DOWN)  == GLFW_PRESS) camera.pan(0.0f, -panSpd);

	return in;
}

int main(int argc, char** argv)
{
#ifdef _WIN32
	SetConsoleOutputCP(CP_UTF8);
#endif
	srand((unsigned int)time(NULL));

	if (!glfwInit()) {
		std::cerr << "Failed to initialize GLFW" << std::endl;
		return -1;
	}
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

	GLFWwindow* window = glfwCreateWindow(WIN_WIDTH, WIN_HEIGHT, WINDOW_TITLE, NULL, NULL);
	if (window == NULL) {
		std::cerr << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);
	// 开启 60Hz 垂直同步以稳定 Intel 核显帧节奏，消除无上限渲染导致的满载降频与转视角掉步抖动
	glfwSwapInterval(1);

	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
	glfwSetKeyCallback(window, key_callback);
	glfwSetMouseButtonCallback(window, mouse_button_callback);
	glfwSetCursorPosCallback(window, cursor_pos_callback);
	glfwSetScrollCallback(window, scroll_callback);

	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
		std::cerr << "Failed to initialize GLAD" << std::endl;
		glfwTerminate();
		return -1;
	}

	glEnable(GL_DEPTH_TEST);

	// 初始化实际帧缓冲尺寸（适配高 DPI 显示器）
	int fbW = WIN_WIDTH, fbH = WIN_HEIGHT;
	glfwGetFramebufferSize(window, &fbW, &fbH);
	camera.aspect = (float)fbW / (float)fbH;

	renderer.init(fbW, fbH);
	scene.init();
	scene.bakeStaticScene(renderer);
	windEffect.init("shaders/wind_vshader.glsl", "shaders/wind_fshader.glsl");
	magicHud.init();
	WIN_WIDTH = fbW;
	WIN_HEIGHT = fbH;
	std::cout << "[渲染管线] 窗口像素: " << fbW << "x" << fbH
			  << ", 内部 HDR 渲染分辨率: " << renderer.getHdrWidth() << "x" << renderer.getHdrHeight()
			  << " (VSync=ON)" << std::endl;

	printHelp();

	double appStart      = glfwGetTime();
	double perfStart     = 0.0;
	double lastPerfPrint = 0.0;
	int    perfFrames    = 0;
	double lastTime      = appStart;
	while (!glfwWindowShouldClose(window)) {
		double now = glfwGetTime();
		float dt = (float)(now - lastTime);
		lastTime = now;
		if (dt > 0.05f) dt = 0.05f;

		ControlInput in = pollContinuousInput(window, dt);
		// 防御性确保骑扫帚飞行状态仅使用 1-第一视角 或 2-跟随视角（禁止全景）
		if (scene.getWizard().isRiding && camera.mode == VIEW_OVERVIEW) {
			camera.setMode(VIEW_FIRST_PERSON);
			cursorReleased = false;
			updateCursorCapture(window);
		}
		if (cursorCaptured && needsMouseSteerCapture()) {
			float alpha = 1.0f - expf(-48.0f * dt);
			float consumeX = (float)(pendingSteerDX * alpha);
			float consumeY = (float)(pendingSteerDY * alpha);
			pendingSteerDX -= consumeX;
			pendingSteerDY -= consumeY;
			if (fabsf(consumeX) > 1e-4f || fabsf(consumeY) > 1e-4f) {
				scene.steerLook(-consumeX * 0.0028f, -consumeY * 0.0024f);
			}
		}
		scene.update(dt, in, camera.mode);

		// 严格门控：高速风痕仅在【骑乘扫帚】+【第一视角】显示；跟飞视角仅保留轻量速度感 FOV 拉伸
		const WizardState& wiz = scene.getWizard();
		float trigSpd = QuidditchScene::windTriggerSpeed();
		float maxSpd  = QuidditchScene::maxWizardSpeed();
		bool  fpRiding = (camera.mode == VIEW_FIRST_PERSON) && wiz.isRiding;
		bool  tpRiding = (camera.mode == VIEW_THIRD_PERSON) && wiz.isRiding;

		float targetF = camera.baseFov;
		if (fpRiding && wiz.currentSpeed >= trigSpd) {
			float t = glm::clamp((wiz.currentSpeed - trigSpd) / (maxSpd - trigSpd), 0.0f, 1.0f);
			targetF += 16.0f * t;
		}
		else if (tpRiding && wiz.currentSpeed >= trigSpd) {
			float t = glm::clamp((wiz.currentSpeed - trigSpd) / (maxSpd - trigSpd), 0.0f, 1.0f);
			targetF += 9.0f * t;
		}
		if (fpRiding && scene.isFlipping()) {
			targetF += 8.0f * sinf(scene.getFlipProgress() * (float)M_PI);
		}
		camera.targetFov = targetF;
		windEffect.update(dt, fpRiding, wiz.currentSpeed, trigSpd, maxSpd);

		glm::vec3 wPos, headPos, fwd, up;
		float wYaw = 0.0f;
		scene.getWizardCameraBasis(wPos, wYaw, headPos, fwd, up);
		camera.update(dt, wPos, wYaw, headPos, fwd, up, wiz.isRiding);

		glm::mat4 view = camera.getViewMatrix();
		glm::mat4 proj = camera.getProjectionMatrix();
		LightingState light = scene.buildLighting();

		// -------- Pass 0：静态阴影按太阳角度缓存 + 第一视角 0 阴影开销 + 第三视角增量 Blit 动态阴影 --------
		bool sunChanged = staticShadowDirty
					   || (lastShadowSkyMode != light.skyMode)
					   || (glm::length(light.sunDir - lastShadowSunDir) > 1e-4f);
		if (sunChanged) {
			renderer.renderStaticShadow(light, scene.getStaticShadowMesh());
			staticShadowDirty = false;
			hadDynamicShadow  = false;
			lastShadowSkyMode = light.skyMode;
			lastShadowSunDir  = light.sunDir;
		}
		if (camera.mode == VIEW_FIRST_PERSON) {
			if (hadDynamicShadow) {
				renderer.copyStaticShadowToActive();
				hadDynamicShadow = false;
			}
		}
		else {
			renderer.beginDynamicShadowPass();
			scene.drawDynamicShadowCasters(renderer, camera.mode);
			renderer.endShadowPass();
			hadDynamicShadow = true;
		}

		// -------- Pass 1：Cook-Torrance PBR 场景 + Early-Z 大气天穹 + 火星粒子 + 加法 HDR 魔咒特效 -> HDR FBO --------
		renderer.beginMainPass(view, proj, camera.eye, light, scene.getElapsedTime());
		scene.draw(renderer, camera.mode);
		renderer.drawSky(view, proj, camera.eye, light, scene.getElapsedTime());
		renderer.drawEmbers(view, proj, scene.getElapsedTime(), scene.isNightMode());
		scene.drawSpellVfx(view, proj, camera.eye, camera.mode);

		// -------- Pass 2：深度 SSAO + 多级 Mipmap HDR Bloom + ACES 色调映射 -> 屏幕 --------
		renderer.endMainAndPostProcess(camera.zNear, camera.zFar, light.exposure);

		// -------- Pass 3：第一人称骑扫帚高速风痕叠加（其他视角与步行状态完全不可见） --------
		if (fpRiding) {
			windEffect.draw(proj);
		}

		// -------- Pass 4：左上角竖版 HUD + 飞行准星（无多余得分大字横幅） --------
		bool lockedNow = scene.isSnitchAimLocked();
		HudState hs;
		hs.isRiding     = wiz.isRiding;
		hs.nearBroom    = scene.isNearBroom();
		hs.skyMode      = scene.getSkyMode();
		hs.windActive   = fpRiding && (wiz.currentSpeed >= trigSpd);
		hs.snitchLocked = lockedNow;
		hs.viewMode     = camera.mode;
		// 飞行速度数字最高 4Hz 刷新，状态切换（骑乘/锁定/视角/天气/换人）依然实时立即响应
		if (!wiz.isRiding) {
			cachedHudSpeedInt = 0;
			lastHudSpeedTime  = -1.0;
		}
		else if (lastHudSpeedTime < 0.0 || (now - lastHudSpeedTime) >= 0.25) {
			cachedHudSpeedInt = (int)(fabsf(wiz.currentSpeed) + 0.5f) * 10;
			lastHudSpeedTime  = now;
		}
		hs.speedInt     = cachedHudSpeedInt;
		hs.catchCount   = scene.getSnitch().catchCount;
		hs.isFlipping   = scene.isFlipping();
		hs.heroIdx      = scene.getHeroIdx();
		magicHud.updateAndDraw(WIN_WIDTH, WIN_HEIGHT, hs);

		magicHud.drawCrosshair(WIN_WIDTH, WIN_HEIGHT, wiz.isRiding, lockedNow);

		glfwSwapBuffers(window);
		glfwPollEvents();

		if (now - appStart >= 1.0) {
			if (perfFrames == 0) {
				perfStart     = now;
				lastPerfPrint = now;
			}
			perfFrames++;
			if (now - lastPerfPrint >= 3.0) {
				double elapsed = now - perfStart;
				double fps = (elapsed > 0.0) ? ((double)perfFrames / elapsed) : 0.0;
				double ms  = (perfFrames > 0) ? (elapsed * 1000.0 / (double)perfFrames) : 0.0;
				std::cout << "[性能统计] 平均帧率: " << fps << " FPS (平均帧耗时: "
						  << ms << " ms, 统计帧数: " << perfFrames << ")" << std::endl;
				lastPerfPrint = now;
			}
		}
	}

	if (perfFrames > 0) {
		double elapsed = glfwGetTime() - perfStart;
		double fps = (elapsed > 0.0) ? ((double)perfFrames / elapsed) : 0.0;
		double ms  = (elapsed * 1000.0) / (double)perfFrames;
		std::cout << "[性能统计] 平均帧率: " << fps << " FPS (平均帧耗时: "
				  << ms << " ms, 统计帧数: " << perfFrames << ")" << std::endl;
	}

	scene.clean();
	windEffect.clean();
	magicHud.clean();
	renderer.clean();
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}
