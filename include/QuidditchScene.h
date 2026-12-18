#ifndef _QUIDDITCH_SCENE_H_
#define _QUIDDITCH_SCENE_H_

// =====================================================================
// QuidditchScene：电影级写实《霍格沃茨之遗》风格 · 魁地奇球场虚拟场景
//   1. 苏格兰高地山谷地形 + 带磨损与粉笔线的椭圆形魁地奇草坪
//   2. 石砌扶壁围墙 + 东西双哥特拱门球员通道 + 环绕木石阶梯看台
//   3. 12 座中世纪木石四学院高塔看台（4 层层级）+ 北侧中央解说席主塔
//   4. 6 个古铜金得分圆环门柱 + 8 座锻铁石砌魔法火盆 + 悬崖霍格沃茨城堡（带烛光窗）+ 禁林松树与岩石
//   5. 核心交互对象 1：写实 5 层霍格沃茨巫师（地面步行 / 骑光轮 2000 3D 飞行）
//   6. 核心交互对象 2：光轮 2000 飞天扫帚（F 骑乘/降落，G 飞来咒，J/K 旋转，[/] 缩放）
//   7. 场景动态元素：4 层雕塑化羽翼金色飞贼（纯自主 3D 灵动穿梭）
// =====================================================================

#include "Angel.h"
#include "TriMesh.h"
#include "TextureManager.h"
#include "SceneRenderer.h"
#include "SpellVfx.h"
#include "SoundEngine.h"
#include "Camera.h"

struct ControlInput {
	float forward;		// W(+1) / S(-1)
	float turn;			// A(+1 左) / D(-1 右)
	float vertical;		// Space(+1 上升) / C(-1 下降)
	float speedAdj;		// E(+1 加速) / Q(-1 减速)
	float broomRot;		// J(+1) / K(-1) 旋转地面扫帚
	float broomScale;	// ](+1) / [(-1) 缩放扫帚
	float sunAdj;		// T(+1) / Y(-1) 调节黄昏夕阳方位与高度
	bool  sprint;		// 按住 Shift 加速（步行慢跑 / 骑扫帚冲刺）
	bool  mouseSteer;	// true = 鼠标控向模式（第一视角/跟飞：W/S 沿视线 3D 飞行，A/D 左右侧飞）
};

struct WizardState {
	glm::vec3 pos;
	float yaw;
	float aimPitch;		// 鼠标控制的上下视线俯仰角（+抬头向上飞，-低头向下俯冲）
	float pitch;
	float roll;
	float mouseBankVel;	// 鼠标水平转向角速度平滑值，驱动飞行压弯侧倾
	float baseSpeed;
	float currentSpeed;
	float leanAngle;
	float walkPhase;
	float runBlend;		// 行走(0) ↔ 疾跑(1) 平滑动作过渡混合因子
	int   flipDir;		// 0=无翻滚, +1=R前滚翻, -1=Q后滚翻
	float flipTimer;	// 翻滚已进行时间 [0, 0.85]
	float flipCooldown;	// 翻滚冷却计时
	bool  isRiding;
	bool  wasNearBroom;
};

struct BroomState {
	glm::vec3 pos;
	float yaw;
	float scale;
	bool  summoning;
};

enum SnitchPhase {
	SNITCH_FLYING  = 0,		// 绕飞巡航（可飞出球场外围，长弧少拐弯，保持高速）
	SNITCH_PULLING = 1,		// 被飞来咒命中，沿白色牵引线疾速拉到巫师面前
	SNITCH_CAUGHT  = 2		// 已抓到眼前展示
};

struct SnitchState {
	glm::vec3   pos;
	float       yaw;
	float       spin;
	float       trajTime;
	SnitchPhase phase;
	glm::vec3   pullStartPos;
	float       pullProgress;
	float       caughtTimer;
	int         catchCount;
	bool        demoHold;		// true = 由演示键 X 抓至手上，持续展示直至再按 X 放飞
};

struct AccioSpellState {
	float     castAnim;		// 魔杖前指抖腕动作剩余时间
	float     flashTimer;	// 方案 A 蓝白电光闪光与银蓝魔咒光束剩余时间
	float     hitBurstTimer;// 命中飞贼星芒爆光剩余时间
	float     cooldown;		// 施法冷却
	bool      didHit;
	glm::vec3 beamTarget;
	glm::vec3 hitBurstPos;
};

class QuidditchScene
{
public:
	QuidditchScene();

	void init();
	void bakeStaticScene(SceneRenderer& renderer);
	void update(float dt, const ControlInput& in, ViewMode viewMode);
	void draw(SceneRenderer& renderer, ViewMode viewMode) const;
	void drawDynamicShadowCasters(SceneRenderer& renderer, ViewMode viewMode) const;
	const TriMesh& getStaticShadowMesh() const { return staticShadowMesh; }
	void drawSpellVfx(const glm::mat4& view, const glm::mat4& proj, const glm::vec3& eye, ViewMode viewMode);

	LightingState buildLighting() const;

	void getWizardCameraBasis(glm::vec3& outPos, float& outYaw,
							  glm::vec3& outHeadPos, glm::vec3& outForward, glm::vec3& outUp) const;

	void steerLook(float dYaw, float dPitch);	// 鼠标控制第一视角御帚飞行方向
	void tryToggleMountBroom();		// F 键：靠近扫帚骑乘 / 飞行中降落
	void summonBroom();				// G 键：“飞来咒”召唤扫帚
	void triggerBroomFlip(int dir);	// R(+1) 前滚翻 / Q(-1) 后滚翻
	void castAccioSnitch(ViewMode viewMode);
	void toggleDemoCatchSnitch();				// X 键：演示一键抓/放金色飞贼
	void toggleDayNight();			// L 键：三种氛围循环切换（晴朗白昼 ↔ 魔幻黄昏 ↔ 深邃星夜）

	// 查询状态
	const WizardState&  getWizard()  const { return wizard; }
	const BroomState&   getBroom()   const { return broom; }
	const SnitchState&  getSnitch()  const { return snitch; }
	int   getSkyMode() const { return skyMode; }
	bool  isNightMode() const { return skyMode == 2; }
	bool  isNearBroom() const { return horizontalDistToBroom() <= 3.8f; }
	bool  isSnitchAimLocked() const;
	bool  isFlipping() const { return wizard.flipDir != 0; }
	float getFlipProgress() const;
	bool  isCatchBannerActive() const;
	float getCatchBannerAlpha() const;
	float getCatchBannerScale() const;
	void cycleHeroCharacter();		// Tab 键：在赫敏 / 哈利·波特 / 罗恩·韦斯莱三名主角间实时切换
	int  getHeroIdx() const { return activeHeroIdx; }
	const wchar_t* getHeroNameW() const;
	const wchar_t* getHouseNameW() const;
	float getElapsedTime() const { return elapsedTime; }

	static float windTriggerSpeed() { return 16.0f; }
	static float maxWizardSpeed()   { return 28.0f; }

	void clean();

private:
	void drawTerrainAndPitch(SceneRenderer& renderer) const;
	void drawWallsAndArches(SceneRenderer& renderer) const;
	void drawRingCorridor(SceneRenderer& renderer) const;			// 球场与观众席之间可进入的 360° 环形廊道（石拱穿洞 + 露天横梁 + 挂旗）
	void drawGoalHoops(SceneRenderer& renderer) const;
	void drawGrandstandsAndTowers(SceneRenderer& renderer) const;	// 对照高塔素材重构 16 座四学院高塔 + 看台 + 中央解说席塔
	void drawFireBraziers(SceneRenderer& renderer) const;
	void drawForestAndCastle(SceneRenderer& renderer) const;		// 高地精致乔木（树干树枝+精细叶纹）+ 岩石 + 霍格沃茨城堡
	void drawCachedDynamicEnv(SceneRenderer& renderer) const;
	void drawBroomModel(SceneRenderer& renderer, const glm::mat4& broomRoot) const;
	void drawParkedBroom(SceneRenderer& renderer) const;
	void drawWizardWalking(SceneRenderer& renderer, bool hideSelfInFP) const;
	void drawWizardOnBroom(SceneRenderer& renderer, bool hideSelfInFP) const;
	void drawFirstPersonWand(SceneRenderer& renderer) const;
	void drawGoldenSnitch(SceneRenderer& renderer) const;
	void drawMedievalTorch(SceneRenderer& renderer, const glm::mat4& baseMat, float scale, bool wallMounted, float colHeight = 0.0f) const;
	void computeHeroPose(glm::mat4 outBones[12], bool riding, float& outPelvisBounce) const;
	void loadActiveHero(int idx);

	glm::mat4 getWizardRidingBaseMatrix() const;
	glm::mat4 computeFirstPersonWandMatrix(glm::vec3& outTipWorld) const;
	glm::vec3 getCatchDisplayPos() const;
	glm::vec3 getWandTipWorldPos(ViewMode viewMode) const;
	float horizontalDistToBroom() const;
	float samplePlayableFloorY(float x, float z) const;
	void  resolveCollisions(glm::vec3& pos, const glm::vec3& prevPos, float radius, bool isRiding) const;

	// 基础 + 写实雕塑化网格集合
	TriMesh meshCube, meshSphere, meshCylinder, meshCone, meshTorus, meshDisk;
	TriMesh meshTerrain, meshArch, meshWallDoorArch, meshCorridorArch, meshCorridorFloor, meshOuterApron, meshPennant;
	TriMesh meshBroomShaft, meshBroomTail;
	TriMesh meshHat, meshCloak, meshSnitchBody, meshSnitchWingSpar, meshSnitchWing, meshBanner;
	TriMesh meshTreeTrunkA, meshTreeTrunkB, meshTreeLeavesA, meshTreeLeavesB, meshRock, meshGrassTuft, meshHouseFlag;
	TriMesh meshTowerStairChute, meshTowerOpenMouth, meshTowerValance;
	TriMesh meshSpireOct, meshSpireOctA, meshSpireOctB, meshSpireQuad, meshSpireQuadA, meshSpireQuadB;
	TriMesh meshTorchCup, meshTorchFlame;
	// 写实自然人物解剖部件网格（保留魔杖用于第一人称持握）+ 三名霍格沃茨 12 骨骼蒙皮主角 + 3D 金色飞贼网格
	TriMesh meshTorso, meshHead, meshUpperArm, meshForeSleeve;
	TriMesh meshThigh, meshShin, meshBoot, meshHand, meshWand;
	TriMesh meshHeroes[3];
	TriMesh meshSnitchModel;

	// 写实风化纹理 + 四学院参考挂毯与院徽纹理 + 植物木纹/叶纹/小旗织物纹理 + 三主角与飞贼贴图
	TextureManager texMgr;
	GLuint texPitch, texStone, texWood, texSlate, texBroom, texRobe, texGold, texGrass, texCorridorFloor, texStandWoodExt;
	GLuint texPennant, texGrassBlade, texTreeBark, texPineFoliage, texSnitchModel;
	GLuint texHeroes[3];
	GLuint texHouseTile[4], texHouseCrest[4], texHouseRoof[4];

	int             activeHeroIdx;	// 0=赫敏, 1=哈利·波特, 2=罗恩·韦斯莱

	WizardState     wizard;
	BroomState      broom;
	SnitchState     snitch;
	AccioSpellState spell;
	SpellVfx        spellVfx;
	SoundEngine     soundEngine;
	ViewMode        lastViewMode;
	int             playerHouseIdx;	// 0=格兰芬多(默认), 1=斯莱特林, 2=拉文克劳, 3=赫奇帕奇（预留后续分院联动）
	int   skyMode;		// 0=苏格兰高地晴朗白昼, 1=霍格沃茨魔幻黄昏, 2=霍格沃茨璀璨星夜
	float sunAzimuth;
	float sunElevation;
	float elapsedTime;

	// 静态合批资源与极少动态环境项缓存（0 模型画质损耗，绘制调用数从 ~2800 降至 ~100）
	struct CachedFlagAnchor {
		glm::mat4 towerModel;
		float     poleY;
		float     poleZ;
		int       house;
		int       towerIdx;
		bool      isHero;
	};
	struct CachedCanopy {
		glm::mat4 model;
		int       variant;
	};
	std::vector<StaticBatch>          staticBatches;
	TriMesh                           staticShadowMesh;
	bool                              staticBaked;
	mutable std::vector<glm::mat4>        cachedTorchEmbers;
	mutable std::vector<glm::mat4>        cachedTorchFlames;
	mutable std::vector<glm::mat4>        cachedPavilionGlass;
	mutable std::vector<CachedFlagAnchor> cachedTowerFlags;
	mutable std::vector<CachedCanopy>     cachedTreeCanopies;
};

#endif
