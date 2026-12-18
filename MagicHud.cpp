#include "MagicHud.h"
#include <vector>
#include <cmath>
#include <cstdio>

#ifdef _WIN32
#include <windows.h>
#endif

// 更窄更长的竖版霍格沃茨羊皮纸卷轴面板（440 x 740：屏幕宽度 <= 20%，大字清晰锐利）
MagicHud::MagicHud()
	: program(0), vao(0), vbo(0), activeTexIdx(0),
	  texReticleIdle(0), texReticleLocked(0), texBanner(0),
	  rectLoc(-1), screenLoc(-1), texLoc(-1), alphaLoc(-1),
	  texW(440), texH(816), bannerW(960), bannerH(220),
	  visible(true), hasState(false)
#ifdef _WIN32
	  , hudDC(NULL), hudBmp(NULL), hudOldBmp(NULL), hudBits(NULL),
	  titleFont(NULL), secFont(NULL), textFont(NULL), keyFont(NULL)
#endif
{
	texPair[0] = texPair[1] = 0;
	lastState = { false, false, 1, false, false, VIEW_OVERVIEW, 0, 0, false, 0 };
}

void MagicHud::init()
{
	program   = InitShader("shaders/hud_vshader.glsl", "shaders/hud_fshader.glsl");
	rectLoc   = glGetUniformLocation(program, "rect");
	screenLoc = glGetUniformLocation(program, "screenSize");
	texLoc    = glGetUniformLocation(program, "hudTex");
	alphaLoc  = glGetUniformLocation(program, "alphaMul");

	const float quad[24] = {
		0.0f, 0.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 1.0f, 0.0f,
		1.0f, 1.0f, 1.0f, 1.0f,
		0.0f, 0.0f, 0.0f, 0.0f,
		1.0f, 1.0f, 1.0f, 1.0f,
		0.0f, 1.0f, 0.0f, 1.0f
	};
	glGenVertexArrays(1, &vao);
	glBindVertexArray(vao);
	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), BUFFER_OFFSET(0));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), BUFFER_OFFSET(2 * sizeof(float)));
	glBindVertexArray(0);

	auto createTex = [](int w, int h) -> GLuint {
		GLuint id = 0;
		glGenTextures(1, &id);
		glBindTexture(GL_TEXTURE_2D, id);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glBindTexture(GL_TEXTURE_2D, 0);
		return id;
	};

	texPair[0]       = createTex(texW, texH);
	texPair[1]       = createTex(texW, texH);
	activeTexIdx     = 0;
	texReticleIdle   = createTex(96, 96);
	texReticleLocked = createTex(96, 96);
	texBanner        = createTex(bannerW, bannerH);

	buildReticleTextures();

	// 预计算 HUD 圆角边框与阴影遮罩（避免重绘时逐像素调用 sqrt）
	const int nPix = texW * texH;
	maskShadow.assign(nPix, 0);
	maskBaseA.assign(nPix, 0);
	maskEdgeAA.assign(nPix, 0.0f);
	rgbaBuf.assign(nPix * 4, 0);
	const float rx0 = 12.0f, ry0 = 12.0f, rx1 = (float)(texW - 12), ry1 = (float)(texH - 12), cr = 14.0f;
	for (int y = 0; y < texH; y++) {
		float vGrad = (float)y / (float)texH;
		for (int x = 0; x < texW; x++) {
			int p = y * texW + x;
			float cx = (x < rx0 + cr) ? (rx0 + cr - x) : ((x > rx1 - cr) ? (x - (rx1 - cr)) : 0.0f);
			float cy = (y < ry0 + cr) ? (ry0 + cr - y) : ((y > ry1 - cr) ? (y - (ry1 - cr)) : 0.0f);
			float sd = sqrtf(cx * cx + cy * cy) - cr;
			if (sd > 0.5f) {
				float sh = 1.0f - glm::clamp(sd / 12.0f, 0.0f, 1.0f);
				maskShadow[p] = 1;
				maskBaseA[p]  = (unsigned char)(sh * sh * 125.0f);
				maskEdgeAA[p] = 0.0f;
			}
			else {
				float baseAlpha = 186.0f + 16.0f * (1.0f - vGrad);
				float edgeAA = glm::clamp(0.5f - sd, 0.0f, 1.0f);
				maskShadow[p] = 0;
				maskBaseA[p]  = (unsigned char)glm::clamp(baseAlpha * edgeAA, 0.0f, 255.0f);
				maskEdgeAA[p] = edgeAA;
			}
		}
	}

#ifdef _WIN32
	BITMAPINFO bmi;
	ZeroMemory(&bmi, sizeof(bmi));
	bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth       = texW;
	bmi.bmiHeader.biHeight      = -texH;
	bmi.bmiHeader.biPlanes      = 1;
	bmi.bmiHeader.biBitCount    = 32;
	bmi.bmiHeader.biCompression = BI_RGB;

	hudDC = CreateCompatibleDC(NULL);
	hudBmp = CreateDIBSection(hudDC, &bmi, DIB_RGB_COLORS, &hudBits, NULL, 0);
	hudOldBmp = (HBITMAP)SelectObject(hudDC, hudBmp);
	SetBkMode(hudDC, TRANSPARENT);

	titleFont = CreateFontW(40, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
							DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
							ANTIALIASED_QUALITY, DEFAULT_PITCH, L"KaiTi");
	secFont   = CreateFontW(29, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
							DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
							ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Microsoft YaHei");
	textFont  = CreateFontW(31, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
							DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
							ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Microsoft YaHei");
	keyFont   = CreateFontW(26, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
							DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
							ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Georgia");
#endif
}

// ---------------------------------------------------------------------
// 生成程序化抗锯齿古典魔法准星纹理（常态淡银白 / 锁中金色飞贼时炽亮金青光环）
// ---------------------------------------------------------------------
void MagicHud::buildReticleTextures()
{
	const int S = 96;
	const float half = (S - 1) * 0.5f;

	for (int mode = 0; mode < 2; mode++) {
		bool locked = (mode == 1);
		std::vector<unsigned char> px(S * S * 4, 0);

		for (int y = 0; y < S; y++) {
			for (int x = 0; x < S; x++) {
				float dx = (float)x - half;
				float dy = (float)y - half;
				float r  = sqrtf(dx * dx + dy * dy);
				float adx = fabsf(dx), ady = fabsf(dy);

				// 1. 中心精致圆点
				float dotA = glm::clamp(1.0f - (r - (locked ? 3.2f : 2.3f)) / 1.4f, 0.0f, 1.0f);

				// 2. 古典魔法菱形细框（|dx| + |dy| = R）
				float diamR = locked ? 20.0f : 16.5f;
				float dDiam = fabsf((adx + ady) - diamR);
				float diamA = glm::clamp(1.0f - (dDiam - 1.1f) / 1.5f, 0.0f, 1.0f);

				// 3. 四向细刻度翼线（上下左右留白）
				float tickInner = locked ? 23.0f : 19.0f;
				float tickOuter = locked ? 35.0f : 30.0f;
				float hTick = (adx >= tickInner && adx <= tickOuter)
							  ? glm::clamp(1.0f - (ady - 1.1f) / 1.3f, 0.0f, 1.0f) : 0.0f;
				float vTick = (ady >= tickInner && ady <= tickOuter)
							  ? glm::clamp(1.0f - (adx - 1.1f) / 1.3f, 0.0f, 1.0f) : 0.0f;
				float tickA = glm::max(hTick, vTick);

				// 4. 锁定飞贼时额外亮起柔和外魔法光环
				float ringA = 0.0f;
				if (locked) {
					float dRing = fabsf(r - 36.0f);
					ringA = glm::clamp(1.0f - (dRing - 1.4f) / 2.6f, 0.0f, 1.0f) * 0.92f;
				}

				float fg = glm::max(glm::max(dotA, diamA * 0.85f), glm::max(tickA * 0.92f, ringA));

				// 柔和暗边提升在亮天空下的辨识度
				float shadowDot = glm::clamp(1.0f - (r - 5.2f) / 2.2f, 0.0f, 1.0f) * 0.35f;
				float shadowDiam = glm::clamp(1.0f - (dDiam - 3.2f) / 2.2f, 0.0f, 1.0f) * 0.32f;
				float sh = glm::max(shadowDot, shadowDiam);

				float a = glm::clamp(fg + sh * (1.0f - fg), 0.0f, 1.0f);
				float mixFg = (a > 0.001f) ? (fg / a) : 0.0f;

				float cr = locked ? 0.56f : 0.94f;
				float cg = locked ? 0.96f : 0.96f;
				float cb = locked ? 1.00f : 0.98f;
				if (locked && (dotA > 0.25f || diamA > 0.25f)) {
					cr = 1.00f; cg = 0.88f; cb = 0.44f; // 内菱形与核心亮金色，外环亮银蓝青！
				}

				int idx = (y * S + x) * 4;
				px[idx + 0] = (unsigned char)glm::clamp(cr * mixFg * 255.0f, 0.0f, 255.0f);
				px[idx + 1] = (unsigned char)glm::clamp(cg * mixFg * 255.0f, 0.0f, 255.0f);
				px[idx + 2] = (unsigned char)glm::clamp(cb * mixFg * 255.0f, 0.0f, 255.0f);
				px[idx + 3] = (unsigned char)glm::clamp(a * (locked ? 245.0f : 210.0f), 0.0f, 255.0f);
			}
		}

		glBindTexture(GL_TEXTURE_2D, locked ? texReticleLocked : texReticleIdle);
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, S, S, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
	}
	glBindTexture(GL_TEXTURE_2D, 0);
}

#ifdef _WIN32
static void drawKeyBadge(HDC hdc, HFONT keyFont, int x, int y, int w, int h,
						 const wchar_t* keyText, bool highlight, bool muted = false)
{
	COLORREF fillCol   = highlight ? RGB(92, 66, 22)
								   : (muted ? RGB(26, 23, 33) : RGB(34, 29, 44));
	COLORREF borderCol = highlight ? RGB(248, 210, 102)
								   : (muted ? RGB(88, 76, 54) : RGB(152, 122, 66));
	COLORREF textCol   = highlight ? RGB(255, 244, 190)
								   : (muted ? RGB(128, 122, 134) : RGB(236, 204, 128));

	HBRUSH br = CreateSolidBrush(fillCol);
	HPEN   pn = CreatePen(PS_SOLID, 2, borderCol);
	HGDIOBJ oldBr = SelectObject(hdc, br);
	HGDIOBJ oldPn = SelectObject(hdc, pn);
	RoundRect(hdc, x, y, x + w, y + h, 10, 10);
	SelectObject(hdc, oldBr);
	SelectObject(hdc, oldPn);
	DeleteObject(br);
	DeleteObject(pn);

	HGDIOBJ oldF = SelectObject(hdc, keyFont);
	SetTextColor(hdc, textCol);
	RECT r = { x, y, x + w, y + h };
	DrawTextW(hdc, keyText, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
	SelectObject(hdc, oldF);
}

static void drawRow(HDC hdc, HFONT keyFont, HFONT textFont,
					int x, int y, int keyW, const wchar_t* keyText,
					const wchar_t* descText, bool highlight = false, bool muted = false)
{
	const int rowH = 44;
	drawKeyBadge(hdc, keyFont, x, y, keyW, rowH, keyText, highlight, muted);
	HGDIOBJ oldF = SelectObject(hdc, textFont);
	COLORREF descCol = highlight ? RGB(255, 234, 150)
								 : (muted ? RGB(132, 128, 144) : RGB(236, 228, 206));
	SetTextColor(hdc, descCol);
	RECT r = { x + keyW + 14, y, 414, y + rowH };
	DrawTextW(hdc, descText, -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
	SelectObject(hdc, oldF);
}

static void drawSectionHeader(HDC hdc, HFONT secFont, int y, const wchar_t* title)
{
	HPEN linePen = CreatePen(PS_SOLID, 2, RGB(104, 84, 46));
	HGDIOBJ oldPn = SelectObject(hdc, linePen);
	MoveToEx(hdc, 30, y + 17, NULL);
	LineTo(hdc, 410, y + 17);
	SelectObject(hdc, oldPn);
	DeleteObject(linePen);

	HBRUSH bgBr = CreateSolidBrush(RGB(20, 17, 26));
	RECT bgR = { 40, y, 250, y + 34 };
	FillRect(hdc, &bgR, bgBr);
	DeleteObject(bgBr);

	HGDIOBJ oldF = SelectObject(hdc, secFont);
	SetTextColor(hdc, RGB(222, 184, 98));
	RECT tr = { 46, y, 280, y + 34 };
	DrawTextW(hdc, title, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
	SelectObject(hdc, oldF);
}

static void drawDiamond(HDC hdc, int cx, int cy, int r, COLORREF col)
{
	POINT pts[4] = { {cx, cy - r}, {cx + r, cy}, {cx, cy + r}, {cx - r, cy} };
	HBRUSH br = CreateSolidBrush(col);
	HPEN   pn = CreatePen(PS_SOLID, 1, col);
	HGDIOBJ oldB = SelectObject(hdc, br);
	HGDIOBJ oldP = SelectObject(hdc, pn);
	Polygon(hdc, pts, 4);
	SelectObject(hdc, oldB);
	SelectObject(hdc, oldP);
	DeleteObject(br);
	DeleteObject(pn);
}
#endif

// ---------------------------------------------------------------------
// 生成屏幕中央得分横幅纹理：『✦ 格兰芬多 +150分 ✦』
// ---------------------------------------------------------------------
void MagicHud::rebuildBannerTexture(const wchar_t* houseNameW)
{
	std::vector<unsigned char> rgba(bannerW * bannerH * 4, 0);

#ifdef _WIN32
	BITMAPINFO bmi;
	ZeroMemory(&bmi, sizeof(bmi));
	bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth       = bannerW;
	bmi.bmiHeader.biHeight      = -bannerH;
	bmi.bmiHeader.biPlanes      = 1;
	bmi.bmiHeader.biBitCount    = 32;
	bmi.bmiHeader.biCompression = BI_RGB;

	void* bits = NULL;
	HDC memDC = CreateCompatibleDC(NULL);
	HBITMAP bmp = CreateDIBSection(memDC, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
	HGDIOBJ oldBmp = SelectObject(memDC, bmp);
	SetBkMode(memDC, TRANSPARENT);

	// 黑色底便于计算高对比度文字与金色饰线 Alpha
	HBRUSH bgBrush = CreateSolidBrush(RGB(12, 10, 18));
	RECT fullR = { 0, 0, bannerW, bannerH };
	FillRect(memDC, &fullR, bgBrush);
	DeleteObject(bgBrush);

	// 上下渐变古金装饰细线与两端菱形
	HPEN goldPen = CreatePen(PS_SOLID, 3, RGB(236, 194, 92));
	HGDIOBJ oldP = SelectObject(memDC, goldPen);
	MoveToEx(memDC, 120, 26, NULL);
	LineTo(memDC, bannerW - 120, 26);
	MoveToEx(memDC, 160, bannerH - 26, NULL);
	LineTo(memDC, bannerW - 160, bannerH - 26);
	SelectObject(memDC, oldP);
	DeleteObject(goldPen);

	drawDiamond(memDC, 108, 26, 7, RGB(255, 224, 128));
	drawDiamond(memDC, bannerW - 108, 26, 7, RGB(255, 224, 128));

	HFONT mainFont = CreateFontW(86, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
								 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
								 ANTIALIASED_QUALITY, DEFAULT_PITCH, L"KaiTi");
	HFONT subFont  = CreateFontW(34, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
								 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
								 ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Microsoft YaHei");

	wchar_t titleBuf[96];
	swprintf(titleBuf, 96, L"✦ %ls +150分 ✦", houseNameW ? houseNameW : L"格兰芬多");

	HGDIOBJ oldF = SelectObject(memDC, mainFont);
	// 轻微深金阴影层增加立体发光质感
	SetTextColor(memDC, RGB(148, 96, 20));
	RECT shR = { 4, 42, bannerW + 4, 142 };
	DrawTextW(memDC, titleBuf, -1, &shR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

	SetTextColor(memDC, RGB(255, 232, 138));
	RECT mainR = { 0, 38, bannerW, 138 };
	DrawTextW(memDC, titleBuf, -1, &mainR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

	SelectObject(memDC, subFont);
	SetTextColor(memDC, RGB(220, 238, 255));
	RECT subR = { 0, 140, bannerW, 184 };
	DrawTextW(memDC, L"飞来咒成功捕获金色飞贼", -1, &subR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
	SelectObject(memDC, oldF);

	const unsigned char* src = (const unsigned char*)bits;
	for (int y = 0; y < bannerH; y++) {
		float vy = ((float)y / (float)bannerH) * 2.0f - 1.0f;
		for (int x = 0; x < bannerW; x++) {
			float vx = ((float)x / (float)bannerW) * 2.0f - 1.0f;
			int idx = (y * bannerW + x) * 4;
			unsigned char b = src[idx + 0];
			unsigned char g = src[idx + 1];
			unsigned char r = src[idx + 2];

			int dr = abs((int)r - 12);
			int dg = abs((int)g - 10);
			int db = abs((int)b - 18);
			int diff = (dr > dg ? dr : dg);
			if (db > diff) diff = db;

			// 椭圆形柔和暗曜石半透明绸带背衬（让金字在任意天空背景下都极为醒目）
			float rad = vx * vx * 1.05f + vy * vy * 1.25f;
			float ribbon = glm::clamp(1.0f - rad, 0.0f, 1.0f);
			float bgA = powf(ribbon, 0.75f) * 168.0f;
			float textBoost = (diff > 4) ? glm::min(255.0f, diff * 2.4f) : 0.0f;
			float finalA = glm::max(bgA, textBoost);

			rgba[idx + 0] = r;
			rgba[idx + 1] = g;
			rgba[idx + 2] = b;
			rgba[idx + 3] = (unsigned char)glm::clamp(finalA, 0.0f, 255.0f);
		}
	}

	DeleteObject(mainFont);
	DeleteObject(subFont);
	SelectObject(memDC, oldBmp);
	DeleteObject(bmp);
	DeleteDC(memDC);
#endif

	glBindTexture(GL_TEXTURE_2D, texBanner);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, bannerW, bannerH, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
	glBindTexture(GL_TEXTURE_2D, 0);
	cachedBannerHouse = houseNameW ? houseNameW : L"格兰芬多";
}

void MagicHud::rebuildTexture(const HudState& s)
{
#ifdef _WIN32
	if (!hudDC || !hudBits) return;
	HDC memDC = hudDC;

	// 1. 深曜石羊皮纸背景
	HBRUSH bgBrush = CreateSolidBrush(RGB(20, 17, 26));
	RECT fullR = { 0, 0, texW, texH };
	FillRect(memDC, &fullR, bgBrush);
	DeleteObject(bgBrush);

	// 2. 古金双线霍格沃茨边框 + 四角菱形纹饰
	{
		HPEN outerPen = CreatePen(PS_SOLID, 3, RGB(188, 150, 76));
		HPEN innerPen = CreatePen(PS_SOLID, 2, RGB(94, 74, 42));
		HGDIOBJ oldB = SelectObject(memDC, GetStockObject(NULL_BRUSH));
		HGDIOBJ oldP = SelectObject(memDC, outerPen);
		RoundRect(memDC, 12, 12, texW - 12, texH - 12, 18, 18);
		SelectObject(memDC, innerPen);
		RoundRect(memDC, 22, 22, texW - 22, texH - 22, 12, 12);
		SelectObject(memDC, oldP);
		SelectObject(memDC, oldB);
		DeleteObject(outerPen);
		DeleteObject(innerPen);

		COLORREF dCol = RGB(222, 184, 98);
		drawDiamond(memDC, 28, 28, 7, dCol);
		drawDiamond(memDC, texW - 29, 28, 7, dCol);
		drawDiamond(memDC, 28, texH - 29, 7, dCol);
		drawDiamond(memDC, texW - 29, texH - 29, 7, dCol);
	}

	// 3. 顶部标题与状态徽标（复用 init() 预创建的抗锯齿字体）
	{
		HGDIOBJ oldF = SelectObject(memDC, titleFont);
		SetTextColor(memDC, RGB(242, 210, 134));
		RECT tr = { 32, 28, 226, 74 };
		DrawTextW(memDC, L"魁地奇场", -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

		SelectObject(memDC, secFont);
		wchar_t statusBuf[64];
		COLORREF stCol = RGB(182, 180, 198);
		if (s.isRiding) {
			if (s.snitchLocked) {
				swprintf(statusBuf, 64, L"✦ 锁定飞贼");
				stCol = RGB(145, 240, 255);
			}
			else if (s.windActive) {
				swprintf(statusBuf, 64, L"疾风 %.1f", s.speedInt * 0.1f);
				stCol = RGB(155, 224, 255);
			}
			else {
				swprintf(statusBuf, 64, L"御帚 %.1f", s.speedInt * 0.1f);
				stCol = RGB(248, 208, 112);
			}
		}
		else if (s.nearBroom) {
			swprintf(statusBuf, 64, L"✦ 可骑乘");
			stCol = RGB(255, 228, 122);
		}
		else {
			swprintf(statusBuf, 64, L"步行中");
		}
		SetTextColor(memDC, stCol);
		RECT sr = { 216, 32, 408, 72 };
		DrawTextW(memDC, statusBuf, -1, &sr, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
		SelectObject(memDC, oldF);
	}

	// -------- 分类一：魔咒与飞行特技 --------
	drawSectionHeader(memDC, secFont, 84, L"✦ 魔咒与扫帚");
	if (!s.isRiding) {
		drawRow(memDC, keyFont, textFont, 32, 130, 84, L"G",
				L"飞来咒 召唤扫帚", !s.nearBroom, false);
		drawRow(memDC, keyFont, textFont, 32, 186, 84, L"F",
				s.nearBroom ? L"骑上扫帚起飞" : L"靠近骑上扫帚",
				s.nearBroom, false);
		drawRow(memDC, keyFont, textFont, 32, 242, 84, L"X",
				L"演示抓 / 放飞贼", false, false);
	}
	else {
		drawRow(memDC, keyFont, textFont, 32, 130, 84, L"左键",
				L"飞来咒 抓飞贼", s.snitchLocked, false);
		drawRow(memDC, keyFont, textFont, 32, 186, 84, L"R / Q",
				(s.viewMode == VIEW_FIRST_PERSON) ? L"前 / 后 滚翻特技" : L"滚翻(仅第一视角)",
				s.isFlipping && (s.viewMode == VIEW_FIRST_PERSON), s.viewMode != VIEW_FIRST_PERSON);
		drawRow(memDC, keyFont, textFont, 32, 242, 84, L"E",
				L"按住疾风加速", s.windActive, false);
		drawRow(memDC, keyFont, textFont, 32, 298, 84, L"F",
				L"降落离开扫帚", false, false);
	}

	int secY = s.isRiding ? 356 : 302;
	// -------- 分类二：视角切换（飞行支持第一视角与跟随跟飞） --------
	drawSectionHeader(memDC, secFont, secY, L"✦ 视角切换");
	drawRow(memDC, keyFont, textFont, 32, secY + 46, 84, L"1",
			s.isRiding ? L"第一视角(飞行)" : L"第一视角",
			s.viewMode == VIEW_FIRST_PERSON, false);
	drawRow(memDC, keyFont, textFont, 32, secY + 102, 84, L"2",
			s.isRiding ? L"跟随视角(跟飞)" : L"跟随视角",
			s.viewMode == VIEW_THIRD_PERSON, false);
	drawRow(memDC, keyFont, textFont, 32, secY + 158, 84, L"3",
			s.isRiding ? L"全景(仅落地可用)" : L"全景视角",
			!s.isRiding && s.viewMode == VIEW_OVERVIEW, s.isRiding);

	int envY = secY + 218;
	// -------- 分类三：环境与面板 --------
	drawSectionHeader(memDC, secFont, envY, L"✦ 环境与面板");
	const wchar_t* heroLabel = s.isRiding ? L"飞行中不可换人"
		: ((s.heroIdx == 1) ? L"哈利(Tab换角色)" : ((s.heroIdx == 2) ? L"罗恩(Tab换角色)" : L"赫敏(Tab换角色)"));
	drawRow(memDC, keyFont, textFont, 32, envY + 46, 94, L"Tab", heroLabel, false, s.isRiding);
	drawRow(memDC, keyFont, textFont, 32, envY + 102, 94, L"L",
			(s.skyMode == 0) ? L"晴昼(L切黄昏)" : ((s.skyMode == 1) ? L"黄昏(L切星夜)" : L"星夜(L切晴昼)"),
			false, false);
	drawRow(memDC, keyFont, textFont, 32, envY + 158, 94, L"H·Alt",
			L"显隐 / 释指针", false, false);

	// 5. BGR -> RGBA（直接查表预计算圆角阴影遮罩，零耗时 sqrt）
	const unsigned char* src = (const unsigned char*)hudBits;
	const int nPix = texW * texH;
	for (int p = 0; p < nPix; p++) {
		int idx = p * 4;
		if (maskShadow[p]) {
			rgbaBuf[idx + 0] = 0;
			rgbaBuf[idx + 1] = 0;
			rgbaBuf[idx + 2] = 0;
			rgbaBuf[idx + 3] = maskBaseA[p];
		}
		else {
			unsigned char b = src[idx + 0];
			unsigned char g = src[idx + 1];
			unsigned char r = src[idx + 2];

			int dr = abs((int)r - 20);
			int dg = abs((int)g - 17);
			int db = abs((int)b - 26);
			int diff = (dr > dg ? dr : dg);
			if (db > diff) diff = db;

			int a = maskBaseA[p];
			if (diff > 3) {
				int extra = (int)(diff * 1.55f * maskEdgeAA[p]);
				a = (a + extra > 255) ? 255 : (a + extra);
			}
			rgbaBuf[idx + 0] = r;
			rgbaBuf[idx + 1] = g;
			rgbaBuf[idx + 2] = b;
			rgbaBuf[idx + 3] = (unsigned char)a;
		}
	}
#endif

	// 双缓冲纹理轮换上传：写入当前未在 GPU 渲染管线中的空闲纹理，避免 Intel 核显 glTexSubImage2D 同步阻塞
	activeTexIdx = 1 - activeTexIdx;
	glBindTexture(GL_TEXTURE_2D, texPair[activeTexIdx]);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, texW, texH, GL_RGBA, GL_UNSIGNED_BYTE, rgbaBuf.data());
	glBindTexture(GL_TEXTURE_2D, 0);
}

void MagicHud::drawQuad(GLuint textureId, float x, float y, float w, float h, int screenW, int screenH, float alpha)
{
	glUseProgram(program);
	glUniform4f(rectLoc, x, y, w, h);
	glUniform2f(screenLoc, (float)screenW, (float)screenH);
	glUniform1f(alphaLoc, alpha);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, textureId);
	glUniform1i(texLoc, 0);

	glDisable(GL_DEPTH_TEST);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glBindVertexArray(vao);
	glDrawArrays(GL_TRIANGLES, 0, 6);
	glBindVertexArray(0);
	glDisable(GL_BLEND);
	glEnable(GL_DEPTH_TEST);
}

void MagicHud::updateAndDraw(int screenW, int screenH, const HudState& state)
{
	if (!visible || screenW <= 0 || screenH <= 0) return;

	if (!hasState || !(state == lastState)) {
		rebuildTexture(state);
		lastState = state;
		hasState = true;
	}

	float margin = screenH * 0.02f;

	float targetH = screenH * 0.48f;
	float targetW = targetH * ((float)texW / (float)texH);
	if (targetW > screenW * 0.20f) {
		targetW = screenW * 0.20f;
		targetH = targetW * ((float)texH / (float)texW);
	}
	drawQuad(texPair[activeTexIdx], margin, margin, targetW, targetH, screenW, screenH, 1.0f);
}

void MagicHud::drawCrosshair(int screenW, int screenH, bool show, bool locked)
{
	if (!show || screenW <= 0 || screenH <= 0) return;
	float size = screenH * (locked ? 0.064f : 0.052f);
	float x = (screenW - size) * 0.5f;
	float y = (screenH - size) * 0.5f;
	drawQuad(locked ? texReticleLocked : texReticleIdle, x, y, size, size, screenW, screenH, 1.0f);
}

void MagicHud::drawCenterBanner(int screenW, int screenH, const wchar_t* houseNameW, float alpha, float scale)
{
	if (alpha <= 0.01f || screenW <= 0 || screenH <= 0) return;
	std::wstring want = houseNameW ? houseNameW : L"格兰芬多";
	if (cachedBannerHouse != want) {
		rebuildBannerTexture(want.c_str());
	}

	float baseW = screenW * 0.50f * scale;
	float baseH = baseW * ((float)bannerH / (float)bannerW);
	float x = (screenW - baseW) * 0.5f;
	float y = screenH * 0.28f - baseH * 0.5f;
	drawQuad(texBanner, x, y, baseW, baseH, screenW, screenH, glm::clamp(alpha, 0.0f, 1.0f));
}

void MagicHud::clean()
{
#ifdef _WIN32
	if (titleFont) { DeleteObject(titleFont); titleFont = NULL; }
	if (secFont)   { DeleteObject(secFont);   secFont = NULL; }
	if (textFont)  { DeleteObject(textFont);  textFont = NULL; }
	if (keyFont)   { DeleteObject(keyFont);   keyFont = NULL; }
	if (hudDC && hudOldBmp) { SelectObject(hudDC, hudOldBmp); hudOldBmp = NULL; }
	if (hudBmp) { DeleteObject(hudBmp); hudBmp = NULL; hudBits = NULL; }
	if (hudDC)  { DeleteDC(hudDC); hudDC = NULL; }
#endif
	if (texPair[0])       glDeleteTextures(1, &texPair[0]);
	if (texPair[1])       glDeleteTextures(1, &texPair[1]);
	if (texReticleIdle)   glDeleteTextures(1, &texReticleIdle);
	if (texReticleLocked) glDeleteTextures(1, &texReticleLocked);
	if (texBanner)        glDeleteTextures(1, &texBanner);
	if (vbo)              glDeleteBuffers(1, &vbo);
	if (vao)              glDeleteVertexArrays(1, &vao);
	if (program)          glDeleteProgram(program);
	texPair[0] = texPair[1] = texReticleIdle = texReticleLocked = texBanner = vbo = vao = program = 0;
}
