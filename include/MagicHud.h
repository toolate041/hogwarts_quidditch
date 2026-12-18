#ifndef _MAGIC_HUD_H_
#define _MAGIC_HUD_H_

// =====================================================================
// MagicHud：霍格沃茨魔法竖版羊皮纸 HUD + 飞行准星 + 中央得分文字特效
//   - 窄长竖版左上角操控面板（440 x 716，宽不超过屏幕 20%，按 H 显隐）
//   - 骑扫帚时屏幕中央渲染精致古典魔法准星（锁中金色飞贼时自动高亮金青色）
//   - 捕获金色飞贼后屏幕中央淡入淡出显示烫金文字特效：『……学院 +150分』
// =====================================================================

#include "Angel.h"
#include "Camera.h"
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

struct HudState {
	bool     isRiding;
	bool     nearBroom;
	int      skyMode;		// 0=晴昼 1=黄昏 2=星夜
	bool     windActive;
	bool     snitchLocked;
	ViewMode viewMode;
	int      speedInt;		// 当前速度的 10 倍取整
	int      catchCount;
	bool     isFlipping;
	int      heroIdx;		// 0=赫敏, 1=哈利, 2=罗恩

	bool operator==(const HudState& o) const {
		return isRiding == o.isRiding && nearBroom == o.nearBroom && skyMode == o.skyMode &&
			   windActive == o.windActive && snitchLocked == o.snitchLocked &&
			   viewMode == o.viewMode && (!isRiding || speedInt == o.speedInt) &&
			   catchCount == o.catchCount && isFlipping == o.isFlipping && heroIdx == o.heroIdx;
	}
};

class MagicHud
{
public:
	MagicHud();

	void init();
	void updateAndDraw(int screenW, int screenH, const HudState& state);
	void drawCrosshair(int screenW, int screenH, bool show, bool locked);
	void drawCenterBanner(int screenW, int screenH, const wchar_t* houseNameW, float alpha, float scale);

	void toggleVisible() { visible = !visible; }
	bool isVisible() const { return visible; }
	void clean();

private:
	void rebuildTexture(const HudState& state);
	void buildReticleTextures();
	void rebuildBannerTexture(const wchar_t* houseNameW);
	void drawQuad(GLuint textureId, float x, float y, float w, float h, int screenW, int screenH, float alpha);

	GLuint program, vao, vbo, texPair[2];
	int    activeTexIdx;
	GLuint texReticleIdle, texReticleLocked, texBanner;
	GLint  rectLoc, screenLoc, texLoc, alphaLoc;
	int    texW, texH;
	int    bannerW, bannerH;
	bool   visible;
	bool   hasState;
	HudState lastState;
	std::wstring cachedBannerHouse;
	std::vector<unsigned char> maskShadow;
	std::vector<unsigned char> maskBaseA;
	std::vector<float>         maskEdgeAA;
	std::vector<unsigned char> rgbaBuf;
#ifdef _WIN32
	HDC     hudDC;
	HBITMAP hudBmp, hudOldBmp;
	void*   hudBits;
	HFONT   titleFont, secFont, textFont, keyFont;
#endif
};

#endif
