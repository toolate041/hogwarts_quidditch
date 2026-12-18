#include "QuidditchScene.h"
#include <cmath>
#include <cstdlib>
#include <iostream>

// 超大规模霍格沃茨魁地奇赛场尺寸与平坦谷底范围（总长 140m × 宽 84m）
static const float PITCH_A  = 70.0f;
static const float PITCH_B  = 42.0f;
static const float FLAT_A   = 92.0f;
static const float FLAT_B   = 64.0f;
static const float TRENCH_Y = -6.50f;	// 下沉式 360° 环形廊道深沟底部标高（低出球场草坪 6.5m）
static const float BROOM_FLIP_DURATION = 0.85f;

// 4 座四角主火盆灯柱（关闭南北两侧过亮灯柱，仅保留四角与拱门火盆）
static const glm::vec3 MAIN_BRAZIER_POS[4] = {
	glm::vec3( 63.0f, 0.0f,  40.0f),
	glm::vec3(-63.0f, 0.0f,  40.0f),
	glm::vec3( 63.0f, 0.0f, -40.0f),
	glm::vec3(-63.0f, 0.0f, -40.0f)
};

// 写实低饱和宝石色调（还原电影《哈利·波特》与《霍格沃茨之遗》，告别卡通亮色）
static const glm::vec3 HOUSE_PRIMARY[4] = {
	glm::vec3(0.46f, 0.09f, 0.11f),		// 格兰芬多 暗牛血红
	glm::vec3(0.08f, 0.28f, 0.17f),		// 斯莱特林 深祖母绿
	glm::vec3(0.10f, 0.18f, 0.36f),		// 拉文克劳 午夜深蓝
	glm::vec3(0.68f, 0.50f, 0.11f)		// 赫奇帕奇 古旧赭黄
};
static const glm::vec3 HOUSE_ACCENT[4] = {
	glm::vec3(0.76f, 0.58f, 0.18f),		// 古铜金
	glm::vec3(0.64f, 0.68f, 0.72f),		// 暗银灰
	glm::vec3(0.60f, 0.38f, 0.20f),		// 氧化铜
	glm::vec3(0.14f, 0.14f, 0.16f)		// 焦炭黑
};

static const wchar_t* HOUSE_NAMES_W[4] = {
	L"格兰芬多", L"斯莱特林", L"拉文克劳", L"赫奇帕奇"
};
static const char* HOUSE_NAMES_UTF8[4] = {
	"格兰芬多", "斯莱特林", "拉文克劳", "赫奇帕奇"
};

// 场外 48 棵精致松林与 22 块高地巨石共享坐标表（绘制与 3D 实体防穿模碰撞共用）
static const float FOREST_TREES[48][3] = {
	{ -114.0f, -50.0f, 2.35f }, { -105.0f,  56.0f, 2.15f }, {  -64.0f,  78.0f, 2.45f },
	{  -28.0f,  88.0f, 2.20f }, {   15.0f,  90.0f, 2.40f }, {   55.0f,  80.0f, 2.25f },
	{   96.0f,  62.0f, 2.30f }, {  118.0f,  28.0f, 2.50f }, {  122.0f, -32.0f, 2.25f },
	{  102.0f, -70.0f, 2.45f }, { -122.0f,   9.0f, 2.35f }, {  -94.0f, -82.0f, 2.20f },
	{   70.0f, -88.0f, 2.35f }, { -140.0f, -28.0f, 2.60f }, {  140.0f,  -6.0f, 2.45f },
	{  -52.0f, -88.0f, 2.15f }, {   38.0f,  96.0f, 2.30f }, {  -82.0f,  74.0f, 2.25f },
	{ -148.0f,  56.0f, 2.70f }, {  150.0f,  52.0f, 2.60f }, { -134.0f, -88.0f, 2.55f },
	{  128.0f, -82.0f, 2.65f }, {  -98.0f, 102.0f, 2.50f }, {   96.0f, 102.0f, 2.45f },
	{   -9.0f, 110.0f, 2.60f }, {  165.0f, -46.0f, 2.80f }, { -165.0f, -46.0f, 2.75f },
	{   46.0f, -104.0f, 2.30f },
	{  -98.0f, -18.0f, 1.95f }, {  -96.0f,  34.0f, 2.05f }, {   98.0f, -18.0f, 2.00f },
	{   96.0f,  36.0f, 1.92f }, {  -12.0f,  74.0f, 1.90f }, {   28.0f,  74.0f, 1.96f },
	{  -44.0f,  72.0f, 1.88f }, {   72.0f,  68.0f, 2.05f }, {  -72.0f,  66.0f, 2.00f },
	{  112.0f,  86.0f, 2.48f }, { -114.0f,  88.0f, 2.52f }, {   62.0f, 112.0f, 2.72f },
	{  -60.0f, 114.0f, 2.68f }, {  152.0f,  18.0f, 2.55f }, { -152.0f,  16.0f, 2.60f },
	{   88.0f, -104.0f, 2.45f }, {  -88.0f, -106.0f, 2.42f }, {  114.0f, -52.0f, 2.38f },
	{  -74.0f,  -88.0f, 2.10f }, {   54.0f,  -78.0f, 2.05f }
};

static const float HIGHLAND_ROCKS[22][4] = {
	{ -102.0f,  24.0f, 4.8f, 2.9f }, {  105.0f,  36.0f, 5.4f, 3.2f }, {  -78.0f, -70.0f, 5.8f, 3.6f },
	{   84.0f, -62.0f, 5.0f, 3.0f }, {  -42.0f,  78.0f, 4.4f, 2.5f }, {   42.0f,  76.0f, 4.9f, 2.7f },
	{ -120.0f, -32.0f, 6.8f, 4.0f }, {  124.0f, -28.0f, 6.4f, 3.8f }, {  -62.0f, -110.0f, 7.6f, 4.6f },
	{   62.0f, -110.0f, 7.2f, 4.4f }, {   0.0f,  96.0f, 5.0f, 2.8f }, { -104.0f,  72.0f, 6.0f, 3.4f },
	{  -92.0f, -10.0f, 3.6f, 2.2f }, {   94.0f,  10.0f, 3.8f, 2.3f }, {  -66.0f,  66.0f, 3.4f, 2.1f },
	{   66.0f,  66.0f, 3.6f, 2.2f }, { -130.0f,  18.0f, 5.2f, 3.1f }, {  132.0f, -10.0f, 5.4f, 3.2f },
	{  -24.0f, -88.0f, 4.2f, 2.5f }, {   28.0f, -86.0f, 4.5f, 2.6f }, {  -96.0f,  -44.0f, 4.4f, 2.6f },
	{   96.0f,  -42.0f, 4.2f, 2.5f }
};

static glm::mat4 alignZDir(const glm::vec3& pos, const glm::vec3& dir, float rXY, float rZ)
{
	glm::vec3 zAxis = glm::normalize(dir);
	glm::vec3 ref = (fabsf(zAxis.y) < 0.92f) ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
	glm::vec3 xAxis = glm::normalize(glm::cross(ref, zAxis));
	glm::vec3 yAxis = glm::cross(zAxis, xAxis);
	glm::mat4 m(1.0f);
	m[0] = glm::vec4(xAxis * rXY, 0.0f);
	m[1] = glm::vec4(yAxis * rXY, 0.0f);
	m[2] = glm::vec4(zAxis * rZ, 0.0f);
	m[3] = glm::vec4(pos, 1.0f);
	return m;
}

QuidditchScene::QuidditchScene()
	: texPitch(0), texStone(0), texWood(0), texSlate(0),
	  texBroom(0), texRobe(0), texGold(0), texGrass(0), texCorridorFloor(0), texStandWoodExt(0),
	  texPennant(0), texGrassBlade(0), texTreeBark(0), texPineFoliage(0), texSnitchModel(0),
	  lastViewMode(VIEW_OVERVIEW), playerHouseIdx(0), activeHeroIdx(0),
	  skyMode(1), sunAzimuth(2.42f), sunElevation(0.24f), elapsedTime(0.0f),
	  staticBaked(false)
{
	// 初始：巫师在球场中圈偏西地面步行，面向悬浮待命的光轮 2000 扫帚
	for (int i = 0; i < 3; i++) texHeroes[i] = 0;
	for (int i = 0; i < 4; i++) { texHouseTile[i] = 0; texHouseCrest[i] = 0; texHouseRoof[i] = 0; }
	wizard.pos = glm::vec3(-3.8f, 0.0f, 0.0f);
	wizard.yaw = (float)M_PI * 0.5f;
	wizard.aimPitch = 0.0f;
	wizard.pitch = 0.0f;
	wizard.roll = 0.0f;
	wizard.mouseBankVel = 0.0f;
	wizard.baseSpeed = 12.0f;
	wizard.currentSpeed = 0.0f;
	wizard.leanAngle = 0.0f;
	wizard.walkPhase = 0.0f;
	wizard.runBlend  = 0.0f;
	wizard.flipDir = 0;
	wizard.flipTimer = 0.0f;
	wizard.flipCooldown = 0.0f;
	wizard.isRiding = false;
	wizard.wasNearBroom = false;

	broom.pos = glm::vec3(2.2f, 0.74f, 0.0f);
	broom.yaw = (float)M_PI * 0.5f;
	broom.scale = 1.0f;
	broom.summoning = false;

	snitch.trajTime = 0.0f;
	snitch.pos = glm::vec3(10.5f, 16.8f, 21.5f);
	snitch.yaw = 0.0f;
	snitch.spin = 0.0f;
	snitch.phase = SNITCH_FLYING;
	snitch.pullStartPos = snitch.pos;
	snitch.pullProgress = 0.0f;
	snitch.caughtTimer = 0.0f;
	snitch.catchCount = 0;
	snitch.demoHold = false;

	spell.castAnim = 0.0f;
	spell.flashTimer = 0.0f;
	spell.hitBurstTimer = 0.0f;
	spell.cooldown = 0.0f;
	spell.didHit = false;
	spell.beamTarget = glm::vec3(0.0f);
	spell.hitBurstPos = glm::vec3(0.0f);
}

void QuidditchScene::init()
{
	// 1. 生成基础几何体与写实雕塑化网格（全部使用固定 location 0/1/2）
	meshCube.generateCube();
	meshSphere.generateSphere(28, 18);
	meshCylinder.generateCylinder(24);
	meshCone.generateCone(24);
	meshTorus.generateTorus(32, 14, 0.068f);
	meshDisk.generateDisk(84);

	meshTerrain.generateHighlandTerrain(160, 720.0f, FLAT_A, FLAT_B);
	meshArch.generateGothicArch(12.5f, 11.4f, 5.6f, 7.0f, 8.6f);
	meshWallDoorArch.generateGothicArch(5.8f, 4.15f, 1.48f, 3.95f, 3.45f);
	meshCorridorArch.generateGothicArch(6.10f, 8.20f, 1.45f, 4.75f, 6.40f);
	meshCorridorFloor.generateEllipticalRing(80, 70.4f, 42.4f, 78.2f, 50.2f, TRENCH_Y, 76.0f, 2.0f);
	meshOuterApron.generateEllipticalRing(80, 77.0f, 49.0f, 88.0f, 60.0f, -0.02f, 42.0f, 3.0f);
	meshPennant.generatePennantTriangle();
	meshBroomShaft.generateBroomShaft();
	meshBroomTail.generateBroomTail();
	meshHat.generateWizardHat();
	meshCloak.generateWizardCloak();
	meshSnitchBody.generateSnitchBody();
	meshSnitchWingSpar.generateSnitchWingSpar();
	meshSnitchWing.generateSnitchWing();
	meshBanner.generateClothBanner(12, 14);
	meshTreeTrunkA.generateTreeTrunkBranches(0);
	meshTreeTrunkB.generateTreeTrunkBranches(1);
	meshTreeLeavesA.generateTreeCanopyFronds(0);
	meshTreeLeavesB.generateTreeCanopyFronds(1);
	meshRock.generateHighlandRock();
	meshGrassTuft.generateGrassTuft();
	meshHouseFlag.generateHouseFlag(16, 8);
	meshTowerStairChute.generateTowerStairChute();
	meshTowerOpenMouth.generateTowerOpenMouthBox();
	meshTowerValance.generateTowerValance(6);
	meshSpireOct.generateTowerSpireRoof(8, true, -1);
	meshSpireOctA.generateTowerSpireRoof(8, true, 0);
	meshSpireOctB.generateTowerSpireRoof(8, true, 1);
	meshSpireQuad.generateTowerSpireRoof(4, true, -1);
	meshSpireQuadA.generateTowerSpireRoof(4, true, 0);
	meshSpireQuadB.generateTowerSpireRoof(4, true, 1);
	meshTorchCup.generateTorchCup();
	meshTorchFlame.generateTorchFlame();

	// 写实自然人物解剖部件（真实人体比例 + 球形无缝关节 + 去五官柔和头型）
	meshTorso.generateWizardTorso();
	meshHead.generateSculptedHead();
	meshUpperArm.generateCapsuleLimb(0.068f, 0.056f, 0.31f);
	meshForeSleeve.generateFlaredSleeve(0.058f, 0.088f, 0.30f);
	meshThigh.generateCapsuleLimb(0.074f, 0.058f, 0.37f);
	meshShin.generateCapsuleLimb(0.056f, 0.044f, 0.35f);
	meshBoot.generateSculptedBoot();
	meshHand.generateSculptedHand();
	meshWand.generateWand();

	meshCube.upload();
	meshSphere.upload();
	meshCylinder.upload();
	meshCone.upload();
	meshTorus.upload();
	meshDisk.upload();
	meshTerrain.upload();
	meshArch.upload();
	meshWallDoorArch.upload();
	meshCorridorArch.upload();
	meshCorridorFloor.upload();
	meshOuterApron.upload();
	meshPennant.upload();
	meshBroomShaft.upload();
	meshBroomTail.upload();
	meshHat.upload();
	meshCloak.upload();
	meshSnitchBody.upload();
	meshSnitchWingSpar.upload();
	meshSnitchWing.upload();
	meshBanner.upload();
	meshTreeTrunkA.upload();
	meshTreeTrunkB.upload();
	meshTreeLeavesA.upload();
	meshTreeLeavesB.upload();
	meshRock.upload();
	meshGrassTuft.upload();
	meshHouseFlag.upload();
	meshTowerStairChute.upload();
	meshTowerOpenMouth.upload();
	meshTowerValance.upload();
	meshSpireOct.upload();
	meshSpireOctA.upload();
	meshSpireOctB.upload();
	meshSpireQuad.upload();
	meshSpireQuadA.upload();
	meshSpireQuadB.upload();
	meshTorchCup.upload();
	meshTorchFlame.upload();
	meshTorso.upload();
	meshHead.upload();
	meshUpperArm.upload();
	meshForeSleeve.upload();
	meshThigh.upload();
	meshShin.upload();
	meshBoot.upload();
	meshHand.upload();
	meshWand.upload();

	// 2. 加载 8 张高分辨率风化写实纹理
	texPitch = texMgr.load("assets/textures/quidditch_pitch.png");
	texStone = texMgr.load("assets/textures/castle_stone.png");
	texWood  = texMgr.load("assets/textures/weathered_wood.png");
	texSlate = texMgr.load("assets/textures/slate_roof.png");
	texBroom = texMgr.load("assets/textures/broom_wood.png");
	texRobe  = texMgr.load("assets/textures/wizard_robe.png");
	texGold  = texMgr.load("assets/textures/snitch_gold.png");
	texGrass = texMgr.load("assets/textures/highland_grass.png");
	texCorridorFloor = texMgr.load("assets/textures/corridor_floor.png");
	texStandWoodExt  = texMgr.load("assets/textures/stand_wood_ext.png");
	texPennant       = texMgr.load("assets/textures/pennant_cloth.png");
	texGrassBlade    = texMgr.load("assets/textures/grass_blade.png");
	texTreeBark      = texMgr.load("assets/textures/tree_bark.png");
	texPineFoliage   = texMgr.load("assets/textures/pine_foliage.png");

	// 加载用户参考素材生成的四学院无缝棋盘格挂毯 + 完整院徽展示贴图
	texHouseTile[0]  = texMgr.load("assets/textures/house_gryffindor_tile.png");
	texHouseTile[1]  = texMgr.load("assets/textures/house_slytherin_tile.png");
	texHouseTile[2]  = texMgr.load("assets/textures/house_ravenclaw_tile.png");
	texHouseTile[3]  = texMgr.load("assets/textures/house_hufflepuff_tile.png");
	texHouseCrest[0] = texMgr.load("assets/textures/house_gryffindor_crest.png");
	texHouseCrest[1] = texMgr.load("assets/textures/house_slytherin_crest.png");
	texHouseCrest[2] = texMgr.load("assets/textures/house_ravenclaw_crest.png");
	texHouseCrest[3] = texMgr.load("assets/textures/house_hufflepuff_crest.png");
	texHouseRoof[0]  = texMgr.load("assets/textures/house_gryffindor_roof.png");
	texHouseRoof[1]  = texMgr.load("assets/textures/house_slytherin_roof.png");
	texHouseRoof[2]  = texMgr.load("assets/textures/house_ravenclaw_roof.png");
	texHouseRoof[3]  = texMgr.load("assets/textures/house_hufflepuff_roof.png");

	// 按需仅加载当前激活的 1 名主角到显存（其余 2 名待 Tab 切换时再加载并释放旧贴图/VBO，节省 ~180MB 核显共享显存）
	loadActiveHero(activeHeroIdx);

	texSnitchModel = texMgr.load("assets/textures/snitch_model.png");
	meshSnitchModel.loadSkinnedMesh("assets/models/golden_snitch.skm");

	spellVfx.init();
	soundEngine.init();
}

static const char* HERO_TEX_PATHS[3] = {
	"assets/textures/wizard_hero.png",
	"assets/textures/wizard_harry.png",
	"assets/textures/wizard_ron.png"
};
static const char* HERO_SKM_PATHS[3] = {
	"assets/models/hero_wizard.skm",
	"assets/models/hero_harry.skm",
	"assets/models/hero_ron.skm"
};

void QuidditchScene::loadActiveHero(int idx)
{
	int target = ((idx % 3) + 3) % 3;
	for (int i = 0; i < 3; i++) {
		if (i == target) continue;
		if (meshHeroes[i].isSkinned()) meshHeroes[i].cleanData();
		if (texHeroes[i] != 0) {
			texMgr.unload(HERO_TEX_PATHS[i]);
			texHeroes[i] = 0;
		}
	}
	activeHeroIdx = target;
	if (texHeroes[target] == 0) {
		texHeroes[target] = texMgr.load(HERO_TEX_PATHS[target]);
	}
	if (!meshHeroes[target].isSkinned()) {
		meshHeroes[target].loadSkinnedMesh(HERO_SKM_PATHS[target]);
	}
}

void QuidditchScene::bakeStaticScene(SceneRenderer& renderer)
{
	for (size_t i = 0; i < staticBatches.size(); i++) {
		staticBatches[i].mesh.cleanData();
	}
	staticBatches.clear();
	staticShadowMesh.cleanData();
	cachedTorchEmbers.clear();
	cachedTorchFlames.clear();
	cachedPavilionGlass.clear();
	cachedTowerFlags.clear();
	cachedTreeCanopies.clear();

	renderer.beginStaticBake(staticBatches, staticShadowMesh);
	drawTerrainAndPitch(renderer);
	drawWallsAndArches(renderer);
	drawRingCorridor(renderer);
	drawGoalHoops(renderer);
	drawGrandstandsAndTowers(renderer);
	drawFireBraziers(renderer);
	drawForestAndCastle(renderer);
	renderer.endStaticBake();

	staticBaked = true;
	std::cout << "[静态合批] 静态批次: " << staticBatches.size()
			  << ", 合并阴影顶点数: " << staticShadowMesh.vertexCount()
			  << ", 动态树冠/旗帜/火焰/玻璃缓存: "
			  << cachedTreeCanopies.size() << "/" << cachedTowerFlags.size()
			  << "/" << cachedTorchFlames.size() << "/" << cachedPavilionGlass.size()
			  << std::endl;
}

float QuidditchScene::samplePlayableFloorY(float x, float z) const
{
	float rPitch = sqrtf((x / 71.2f) * (x / 71.2f) + (z / 43.2f) * (z / 43.2f));
	if (rPitch <= 1.0f) return 0.0f;

	float rCorrOut = sqrtf((x / 77.2f) * (x / 77.2f) + (z / 49.2f) * (z / 49.2f));
	if (rCorrOut < 1.0f) return TRENCH_Y;

	return TriMesh::sampleTerrainHeight(x, z, FLAT_A, FLAT_B);
}

void QuidditchScene::resolveCollisions(glm::vec3& pos, const glm::vec3& prevPos, float radius, bool isRiding) const
{
	auto eRad = [](float px, float pz, float a, float b) -> float {
		float nx = px / a, nz = pz / b;
		return sqrtf(nx * nx + nz * nz);
	};

	// 区分“台面/木桥高度层”与“下沉深沟廊道内部”：在下沉廊道内部时四周外墙完全封闭，不可从地下穿出
	bool aboveDeckLevel = (prevPos.y >= -0.25f);
	bool onEWBridge = aboveDeckLevel && (fabsf(pos.z) < 3.15f && fabsf(pos.x) > 69.5f && fabsf(pos.x) < 78.2f && pos.y >= -0.25f);

	// B. 内围加高护墙（顶面 +3.72m）与 7m 下沉石砌挡土壁实体碰撞
	if (!onEWBridge) {
		float wallTopY = 3.78f;
		float footY = pos.y - (isRiding ? 0.80f : 0.0f);
		if (footY < wallTopY) {
			float rInPrev  = eRad(prevPos.x, prevPos.z, 70.25f - radius, 42.25f - radius);
			float rInNew   = eRad(pos.x,     pos.z,     70.25f - radius, 42.25f - radius);
			float rOutPrev = eRad(prevPos.x, prevPos.z, 71.85f + radius, 43.85f + radius);
			float rOutNew  = eRad(pos.x,     pos.z,     71.85f + radius, 43.85f + radius);
			if (isRiding && (prevPos.y - 0.80f >= 3.45f) && rInNew > 1.0f && rOutNew < 1.0f) {
				pos.y = glm::max(pos.y, 4.58f);
			}
			else if (rInPrev <= 1.02f && rInNew > 1.0f) {
				pos.x /= rInNew;
				pos.z /= rInNew;
			}
			else if (rOutPrev >= 0.98f && rOutNew < 1.0f) {
				pos.x /= rOutNew;
				pos.z /= rOutNew;
			}
			else if (rInNew > 1.0f && rOutNew < 1.0f) {
				if (fabsf(rInNew - 1.0f) < fabsf(1.0f - rOutNew)) {
					pos.x /= rInNew; pos.z /= rInNew;
				}
				else {
					pos.x /= rOutNew; pos.z /= rOutNew;
				}
			}
		}
	}

	// C. 外圈看台橡木深沟底墙 + 东西地下封闭石墙 + 斜坡阶梯看台实体碰撞（深沟内 360° 全封闭！）
	{
		float theta = atan2f(pos.z / 49.2f, pos.x / 77.2f);
		bool inGateGap = aboveDeckLevel && (fabsf(sinf(theta)) < 0.145f);
		float rStInNew  = eRad(pos.x, pos.z, 76.85f - radius, 48.85f - radius);
		float rStOutNew = eRad(pos.x, pos.z, 85.85f + radius, 57.85f + radius);
		if (!inGateGap && rStInNew > 1.0f && rStOutNew < 1.0f) {
			float rCenter = eRad(pos.x, pos.z, 77.2f, 49.2f);
			float tFrac = glm::clamp((rCenter - 1.0f) / 0.12f, 0.0f, 1.0f);
			float standTopY = 6.62f + tFrac * 6.40f;
			if (pos.y - 0.80f < standTopY) {
				float rStInPrev  = eRad(prevPos.x, prevPos.z, 76.85f - radius, 48.85f - radius);
				float rStOutPrev = eRad(prevPos.x, prevPos.z, 85.85f + radius, 57.85f + radius);
				if (isRiding && (prevPos.y - 0.80f >= standTopY - 0.85f)) {
					pos.y = standTopY + 0.80f;
				}
				else if (rStInPrev <= 1.02f) {
					pos.x /= rStInNew;
					pos.z /= rStInNew;
				}
				else if (rStOutPrev >= 0.98f) {
					pos.x /= rStOutNew;
					pos.z /= rStOutNew;
				}
				else if (fabsf(rStInNew - 1.0f) < fabsf(1.0f - rStOutNew)) {
					pos.x /= rStInNew; pos.z /= rStInNew;
				}
				else {
					pos.x /= rStOutNew; pos.z /= rStOutNew;
				}
			}
		}
	}

	// D. 廊道内部实体结构碰撞（严格限定局部 5m 邻域判定，彻底修复远端平面误匹配瞬移 Bug！）
	{
		const int standSegs = 40;
		const float ca = 74.40f, cb = 46.40f;
		float rBandIn  = eRad(pos.x, pos.z, 70.6f, 42.6f);
		float rBandOut = eRad(pos.x, pos.z, 77.8f, 49.8f);
		if (rBandIn >= 0.95f && rBandOut <= 1.05f) {
			// D1. 8 座下沉石拱门柱墩与拱顶过梁实体碰撞
			const int archBays[8] = { 3, 7, 13, 17, 23, 27, 33, 37 };
			for (int k = 0; k < 8; k++) {
				int idx = archBays[k];
				float a0 = 2.0f * (float)M_PI * idx / standSegs;
				float a1 = 2.0f * (float)M_PI * (idx + 1) / standSegs;
				glm::vec3 c0(ca * cosf(a0), 0.0f, cb * sinf(a0));
				glm::vec3 c1(ca * cosf(a1), 0.0f, cb * sinf(a1));
				glm::vec3 cMid = (c0 + c1) * 0.5f;
				float dx = pos.x - cMid.x, dz = pos.z - cMid.z;
				if (dx * dx + dz * dz > 25.0f) continue;

				glm::vec3 tang = glm::normalize(c1 - c0);
				glm::vec3 inward = glm::normalize(glm::cross(tang, glm::vec3(0.0f, 1.0f, 0.0f)));
				float dT = dx * tang.x + dz * tang.z;
				float dN = dx * inward.x + dz * inward.z;
				float prevDT = (prevPos.x - cMid.x) * tang.x + (prevPos.z - cMid.z) * tang.z;

				if (fabsf(dN) < 3.6f && fabsf(dT) < 0.78f + radius && pos.y - 0.80f < 1.75f) {
					float pierHalfW = 2.25f - radius;
					if (fabsf(dN) > pierHalfW) {
						float push = fabsf(dN) - pierHalfW;
						pos -= inward * ((dN > 0.0f ? 1.0f : -1.0f) * push);
					}
					float uArch = glm::clamp(fabsf(dN) / 2.375f, 0.0f, 1.0f);
					float archOpenY = -6.50f + 3.968f + powf(glm::max(0.0f, 1.0f - uArch * uArch * 0.85f), 0.82f) * (6.40f - 3.968f);
					if (pos.y > archOpenY - 0.58f && pos.y - 0.80f < 1.72f) {
						if (prevPos.y < archOpenY - 0.55f) {
							pos.y = glm::min(pos.y, archOpenY - 0.58f);
						}
						else if (prevPos.y - 0.80f >= 1.50f) {
							pos.y = glm::max(pos.y, 2.52f);
						}
						else {
							float sgn = (prevDT >= 0.0f) ? 1.0f : -1.0f;
							pos += tang * (sgn * (0.80f + radius) - dT);
						}
					}
				}
			}

			// D2. 18 根露天粗橡木横梁实体碰撞（y = +2.35f）
			for (int i = 0; i < standSegs; i += 2) {
				if (i == 0 || i == standSegs - 1 || i == standSegs / 2 - 1 || i == standSegs / 2) continue;
				float a0 = 2.0f * (float)M_PI * i / standSegs;
				float a1 = 2.0f * (float)M_PI * (i + 1) / standSegs;
				glm::vec3 c0(ca * cosf(a0), 0.0f, cb * sinf(a0));
				glm::vec3 c1(ca * cosf(a1), 0.0f, cb * sinf(a1));
				glm::vec3 cMid = (c0 + c1) * 0.5f;
				float dx = pos.x - cMid.x, dz = pos.z - cMid.z;
				if (dx * dx + dz * dz > 25.0f) continue;

				glm::vec3 tang = glm::normalize(c1 - c0);
				float dT = dx * tang.x + dz * tang.z;
				float prevDT = (prevPos.x - cMid.x) * tang.x + (prevPos.z - cMid.z) * tang.z;

				if (fabsf(dT) < 0.24f + radius && pos.y > 1.42f && pos.y < 3.35f) {
					if (prevPos.y <= 1.95f) {
						pos.y = glm::min(pos.y, 1.42f);
					}
					else if (prevPos.y >= 2.85f) {
						pos.y = glm::max(pos.y, 3.35f);
					}
					else {
						float sgn = (prevDT >= 0.0f) ? 1.0f : -1.0f;
						pos += tang * (sgn * (0.26f + radius) - dT);
					}
				}
			}
		}
	}

	// E. 16 座四学院高塔 + 前出入口梯道厢精确有向包围盒碰撞（贴合塔体与斜坡入口，完全杜绝穿模）
	{
		const int numTowers = 16;
		const float ta = 84.8f, tb = 56.6f;
		for (int i = 0; i < numTowers; i++) {
			float ang = 2.0f * (float)M_PI * i / numTowers + 0.196f;
			float tx = ta * cosf(ang), tz = tb * sinf(ang);
			bool isTall = (i == 1 || i == 3 || i == 4 || i == 6 || i == 9 || i == 11 || i == 12 || i == 14);
			float towerH = isTall ? 56.0f : 47.0f;
			float dx = pos.x - tx, dz = pos.z - tz;
			if (dx * dx + dz * dz > 144.0f) continue;

			float faceYaw = atan2f(-tx, -tz);
			float sinY = sinf(faceYaw), cosY = cosf(faceYaw);
			float lx = dx * cosY - dz * sinY;
			float lz = dx * sinY + dz * cosY;
			bool adjusted = false;

			// E1. 主塔身与上部观赛亭包围盒
			if (pos.y - 0.75f < towerH) {
				float halfW = 4.05f + radius;
				float halfD = 3.95f + radius;
				if (fabsf(lx) < halfW && fabsf(lz) < halfD) {
					float px = halfW - fabsf(lx);
					float pz = halfD - fabsf(lz);
					if (px < pz) lx = (lx >= 0.0f) ? halfW : -halfW;
					else         lz = (lz >= 0.0f) ? halfD : -halfD;
					adjusted = true;
				}
			}

			// E2. 看台前方斜坡入口通道厢包围盒（禁止人物/飞贼穿入通道壁或基座）
			if (pos.y - 0.75f < 12.1f) {
				float cHalfW = 2.28f + radius;
				float cZMin  = 3.10f;
				float cZMax  = 6.20f + radius;
				if (fabsf(lx) < cHalfW && lz > cZMin && lz < cZMax) {
					if (isRiding && (prevPos.y - 0.75f >= 11.2f)) {
						pos.y = glm::max(pos.y, 12.15f);
					}
					else {
						float px = cHalfW - fabsf(lx);
						float pzF = cZMax - lz;
						if (px < pzF) lx = (lx >= 0.0f) ? cHalfW : -cHalfW;
						else          lz = cZMax;
						adjusted = true;
					}
				}
			}

			if (adjusted) {
				pos.x = tx + lx * cosY + lz * sinY;
				pos.z = tz - lx * sinY + lz * cosY;
			}
		}
	}

	// E. 北侧中央解说席主塔实体包络碰撞 (0, 0, -58.5)
	{
		float halfX = 6.75f + radius, halfZ = 4.95f + radius;
		float dz = pos.z + 58.5f;
		if (pos.y < 43.0f && fabsf(pos.x) < halfX && fabsf(dz) < halfZ) {
			float px = halfX - fabsf(pos.x);
			float pz = halfZ - fabsf(dz);
			if (px < pz) pos.x = (pos.x >= 0.0f ? halfX : -halfX);
			else         pos.z = -58.5f + (dz >= 0.0f ? halfZ : -halfZ);
		}
	}

	// F. 6 座得分圆环球门完整 3D 实体碰撞（石砌底座 + 古铜立柱 + 圆环本体防穿模 + 防高速穿透，圆环中心仍通透可飞穿！）
	{
		const float zPos[3]   = { -11.0f, 0.0f, 11.0f };
		const float height[3] = {  12.5f, 18.5f, 14.8f };
		const float hoopR     = 3.55f;
		const float tubeR     = 0.30f;
		for (int side = -1; side <= 1; side += 2) {
			float px = side * 58.0f;
			for (int k = 0; k < 3; k++) {
				// F1. 石砌柱座（r=1.00）与古铜金立柱（含基环与颈托）
				float footY = isRiding ? (pos.y - 0.85f) : pos.y;
				if (footY < height[k] + 0.25f) {
					float dx = pos.x - px, dz = pos.z - zPos[k];
					float d = sqrtf(dx * dx + dz * dz);
					float colR = (footY < 1.15f) ? 1.00f : 0.45f;
					float minR = colR + radius;
					if (d < minR) {
						float ux = (d > 1e-4f) ? (dx / d) : ((prevPos.x >= px) ? 1.0f : -1.0f);
						float uz = (d > 1e-4f) ? (dz / d) : 0.0f;
						pos.x = px + ux * minR;
						pos.z = zPos[k] + uz * minR;
					}
				}

				// F2. 古铜金得分圆环本体 3D 圆环面碰撞（含高速冲刺跨平面防穿透；环心仍留有宽敞飞行通道）
				float cy = height[k] + hoopR;
				float minTube = tubeR + radius;

				// 高速跨越 x=px 平面时，若交点落在环框实体厚度内则推回入射侧，杜绝高速冲刺穿环
				float prevDx = prevPos.x - px;
				float curDx  = pos.x - px;
				if (prevDx * curDx <= 0.0f && fabsf(curDx - prevDx) > 1e-4f) {
					float t = glm::clamp((px - prevPos.x) / (pos.x - prevPos.x), 0.0f, 1.0f);
					float yCross = prevPos.y + (pos.y - prevPos.y) * t;
					float zCross = prevPos.z + (pos.z - prevPos.z) * t;
					float rCross = sqrtf((yCross - cy) * (yCross - cy) + (zCross - zPos[k]) * (zCross - zPos[k]));
					if (fabsf(rCross - hoopR) < minTube) {
						float sideSign = (prevDx >= 0.0f) ? 1.0f : -1.0f;
						pos.x = px + sideSign * minTube;
					}
				}

				// 精确 3D 圆环面法向推离（检查角色身体上下两点，防止头部/扫帚尾部擦穿环框）
				const int ySamples = isRiding ? 2 : 1;
				const float yOffs[2] = { -0.25f, 0.42f };
				for (int s = 0; s < ySamples; s++) {
					float dx = pos.x - px;
					float dy = (pos.y + (isRiding ? yOffs[s] : 0.0f)) - cy;
					float dz = pos.z - zPos[k];
					float rYZ = sqrtf(dy * dy + dz * dz);
					if (fabsf(dx) < minTube && rYZ < hoopR + minTube && rYZ > hoopR - minTube) {
						float uy = (rYZ > 1e-4f) ? (dy / rYZ) : 1.0f;
						float uz = (rYZ > 1e-4f) ? (dz / rYZ) : 0.0f;
						float dr = rYZ - hoopR;
						float distToTube = sqrtf(dx * dx + dr * dr);
						if (distToTube < minTube) {
							float nx, ny, nz;
							if (distToTube > 1e-4f) {
								nx = dx / distToTube;
								float nr = dr / distToTube;
								ny = uy * nr;
								nz = uz * nr;
							}
							else {
								nx = (prevPos.x >= px) ? 1.0f : -1.0f;
								ny = 0.0f;
								nz = 0.0f;
							}
							float push = minTube - distToTube;
							pos.x += nx * push;
							pos.y += ny * push;
							pos.z += nz * push;
						}
					}
				}
			}
		}
	}

	// G. 东西两座宏伟哥特石拱门实体侧墩与拱顶过梁（中心拱洞与桥下深沟全通透）
	for (int side = -1; side <= 1; side += 2) {
		float ax = side * 77.4f;
		if (fabsf(pos.x - ax) < 3.0f + radius && fabsf(pos.z) < 6.45f + radius && pos.y > -0.25f && pos.y < 12.2f) {
			if (fabsf(pos.z) > 3.35f - radius || pos.y > 7.85f) {
				pos.x = ax + ((pos.x >= ax) ? (3.0f + radius) : -(3.0f + radius));
			}
		}
	}

	// G2. 场外 48 棵高地松树实体碰撞（粗树干圆柱 + 渐细树冠圆锥包络，防止人物与飞贼穿树）
	for (int i = 0; i < 48; i++) {
		float tx = FOREST_TREES[i][0], tz = FOREST_TREES[i][1], s = FOREST_TREES[i][2];
		float dx = pos.x - tx, dz = pos.z - tz;
		float maxRange = 3.6f * s + radius;
		if (dx * dx + dz * dz > maxRange * maxRange) continue;

		float gy = TriMesh::sampleTerrainHeight(tx, tz, FLAT_A, FLAT_B) - 0.18f;
		int variant = i % 2;
		float trunkH = (variant == 0) ? 7.6f : 7.0f;
		float spreadMul = (variant == 0) ? 1.00f : 1.24f;
		float hLocal = (pos.y - gy) / s;
		if (hLocal >= -0.6f && hLocal < trunkH + 1.35f) {
			float colR = 0.48f * s + radius;
			if (hLocal >= 1.55f) {
				float u = glm::clamp((hLocal - 1.75f) / (trunkH - 0.55f), 0.0f, 1.0f);
				float canopyR = glm::mix(2.65f * spreadMul, 0.58f, u) * s + radius;
				if (canopyR > colR) colR = canopyR;
			}
			float d = sqrtf(dx * dx + dz * dz);
			if (d < colR) {
				if (isRiding && hLocal > trunkH + 0.55f && ((prevPos.y - gy) / s) >= trunkH + 0.50f) {
					pos.y = glm::max(pos.y, gy + (trunkH + 1.35f) * s + 0.35f);
				}
				else {
					float ux = (d > 1e-4f) ? (dx / d) : 1.0f;
					float uz = (d > 1e-4f) ? (dz / d) : 0.0f;
					pos.x = tx + ux * colR;
					pos.z = tz + uz * colR;
				}
			}
		}
	}

	// G3. 场外 22 块冰川花岗岩巨石实体旋转椭球碰撞（平滑绕行与上表面托起，彻底杜绝穿石）
	for (int i = 0; i < 22; i++) {
		float rx0 = HIGHLAND_ROCKS[i][0], rz0 = HIGHLAND_ROCKS[i][1];
		float rx  = HIGHLAND_ROCKS[i][2], ry  = HIGHLAND_ROCKS[i][3];
		float dx = pos.x - rx0, dz = pos.z - rz0;
		float maxR = rx * 1.20f + radius;
		if (dx * dx + dz * dz > maxR * maxR) continue;

		float gy = TriMesh::sampleTerrainHeight(rx0, rz0, FLAT_A, FLAT_B);
		float cy = gy + ry * 0.25f;
		float rot = i * 0.75f;
		float cR = cosf(rot), sR = sinf(rot);
		float lx = dx * cR - dz * sR;
		float lz = dx * sR + dz * cR;

		float ax = rx * 1.12f + radius;
		float az = rx * 0.80f * 1.12f + radius;
		float ay = ry * 1.10f + (isRiding ? 0.75f : 0.35f);

		if (!isRiding) {
			float qH = sqrtf((lx / ax) * (lx / ax) + (lz / az) * (lz / az));
			if (qH < 1.0f) {
				if (qH < 1e-4f) { lx = ax; lz = 0.0f; }
				else            { lx /= qH; lz /= qH; }
				pos.x = rx0 + lx * cR + lz * sR;
				pos.z = rz0 - lx * sR + lz * cR;
			}
		}
		else {
			float ly = pos.y - cy;
			float q = sqrtf((lx / ax) * (lx / ax) + (ly / ay) * (ly / ay) + (lz / az) * (lz / az));
			if (q < 1.0f) {
				if (q < 1e-4f) { ly = ay; }
				else           { lx /= q; ly /= q; lz /= q; }
				pos.x = rx0 + lx * cR + lz * sR;
				pos.z = rz0 - lx * sR + lz * cR;
				pos.y = cy + ly;
			}
		}
	}

	// H. 地面/深沟底面/东西过沟木桥及木桥两侧栏杆实体约束
	float floorY = samplePlayableFloorY(pos.x, pos.z);
	if (fabsf(pos.z) < 3.65f + radius && fabsf(pos.x) > 70.0f && fabsf(pos.x) < 77.6f) {
		if (prevPos.y >= -0.35f) {
			floorY = glm::max(floorY, 0.03f);
			if (fabsf(pos.z) > 3.10f - radius && pos.y < 1.75f) {
				pos.z = (pos.z >= 0.0f) ? (3.10f - radius) : -(3.10f - radius);
			}
		}
		else {
			pos.y = glm::min(pos.y, -1.25f);
		}
	}
	if (isRiding) {
		pos.y = glm::clamp(pos.y, floorY + 1.35f, 75.0f);
	}
	else {
		pos.y = floorY;
	}
}

float QuidditchScene::horizontalDistToBroom() const
{
	glm::vec2 a(wizard.pos.x, wizard.pos.z);
	glm::vec2 b(broom.pos.x, broom.pos.z);
	return glm::length(a - b);
}

void QuidditchScene::steerLook(float dYaw, float dPitch)
{
	wizard.yaw += dYaw;
	wizard.aimPitch = glm::clamp(wizard.aimPitch + dPitch, glm::radians(-62.0f), glm::radians(62.0f));
	// 累积鼠标水平转向速率，在飞行时转化为自然的扫帚压弯侧倾角
	wizard.mouseBankVel = glm::clamp(wizard.mouseBankVel + dYaw * 10.0f, -1.5f, 1.5f);
}

void QuidditchScene::tryToggleMountBroom()
{
	if (!wizard.isRiding) {
		float dist = horizontalDistToBroom();
		if (dist <= 3.8f) {
			wizard.isRiding = true;
			broom.summoning = false;
			wizard.pos = glm::vec3(broom.pos.x, 2.7f, broom.pos.z);
			wizard.yaw = broom.yaw;
			wizard.aimPitch = 0.05f;
			wizard.pitch = 0.0f;
			wizard.roll = 0.0f;
			wizard.flipDir = 0;
			wizard.flipTimer = 0.0f;
			wizard.flipCooldown = 0.0f;
			wizard.currentSpeed = 0.0f;
			soundEngine.playMountWhoosh(true);
			std::cout << "[扫帚交互] 已骑上光轮 2000 升空！1/2 键切换第一视角与跟飞视角（按 Alt 释放鼠标可自由环绕），WASD 移动，E 加速，R/Q 滚翻，F 降落。" << std::endl;
		}
		else {
			std::cout << "[扫帚交互] 距离光轮 2000 太远（约 " << (int)dist
					  << "m），请走近到金色光环旁再按 F，或按 G 施展“飞来咒”召唤扫帚！" << std::endl;
		}
	}
	else {
		wizard.isRiding = false;
		glm::vec3 leftDir(cos(wizard.yaw), 0.0f, -sin(wizard.yaw));
		wizard.aimPitch = 0.0f;
		wizard.pitch = 0.0f;
		wizard.roll = 0.0f;
		wizard.flipDir = 0;
		wizard.flipTimer = 0.0f;
		wizard.mouseBankVel = 0.0f;
		wizard.currentSpeed = 0.0f;
		wizard.leanAngle = 0.0f;
		float floorY = samplePlayableFloorY(wizard.pos.x, wizard.pos.z);
		glm::vec3 dPos = wizard.pos;
		wizard.pos.y = floorY;
		resolveCollisions(wizard.pos, dPos, 0.55f, false);
		broom.pos = wizard.pos + leftDir * 1.9f;
		broom.pos.y = wizard.pos.y + 0.74f;
		broom.yaw = wizard.yaw;
		broom.summoning = false;
		wizard.wasNearBroom = true;
		soundEngine.setWindParams(0.0f, 0.0f, false);
		soundEngine.playMountWhoosh(false);
		std::cout << "[扫帚交互] 已降落并离开扫帚，恢复步行模式。" << std::endl;
	}
}

void QuidditchScene::summonBroom()
{
	if (wizard.isRiding) {
		std::cout << "[飞来咒] 你已经在骑乘光轮 2000 了！" << std::endl;
		return;
	}
	broom.summoning = true;
	std::cout << "[飞来咒] “光轮 2000 飞来！”——扫帚正穿过球场飞向你..." << std::endl;
}

void QuidditchScene::toggleDayNight()
{
	skyMode = (skyMode + 1) % 3;
	const char* names[3] = {
		"苏格兰高地晴朗白昼",
		"霍格沃茨魔幻黄昏",
		"深邃霍格沃茨星夜"
	};
	std::cout << "[大气光照] 已切换为：" << names[skyMode] << std::endl;
}

void QuidditchScene::triggerBroomFlip(int dir)
{
	if (!wizard.isRiding) {
		std::cout << "[特技] 需先骑上光轮 2000 才能做空中前后滚翻！" << std::endl;
		return;
	}
	if (wizard.flipDir != 0 || wizard.flipCooldown > 0.0f) return;

	wizard.flipDir      = (dir >= 0) ? 1 : -1;
	wizard.flipTimer    = 0.0f;
	wizard.flipCooldown = 1.65f;
	soundEngine.playMountWhoosh(dir > 0);
	std::cout << (dir > 0 ? "[特技] 光轮 2000 空中前滚翻！"
						  : "[特技] 光轮 2000 空中后滚翻拉升！") << std::endl;
}

float QuidditchScene::getFlipProgress() const
{
	if (wizard.flipDir == 0) return 0.0f;
	return glm::clamp(wizard.flipTimer / BROOM_FLIP_DURATION, 0.0f, 1.0f);
}

static const wchar_t* HERO_NAMES_W[3] = { L"赫敏·格兰杰", L"哈利·波特", L"罗恩·韦斯莱" };

void QuidditchScene::cycleHeroCharacter()
{
	int nextIdx = (activeHeroIdx + 1) % 3;
	loadActiveHero(nextIdx);
	const char* heroUtf8[3] = { "赫敏·格兰杰", "哈利·波特", "罗恩·韦斯莱" };
	std::cout << "[主角切换] 当前已切换为：" << heroUtf8[activeHeroIdx] << std::endl;
}

const wchar_t* QuidditchScene::getHeroNameW() const
{
	return HERO_NAMES_W[activeHeroIdx % 3];
}

const wchar_t* QuidditchScene::getHouseNameW() const
{
	return HOUSE_NAMES_W[playerHouseIdx % 4];
}

glm::vec3 QuidditchScene::getCatchDisplayPos() const
{
	glm::vec3 wPos, headPos, aimFwd, baseUp;
	float wYaw = 0.0f;
	getWizardCameraBasis(wPos, wYaw, headPos, aimFwd, baseUp);
	glm::vec3 camUp = glm::normalize(glm::mix(glm::vec3(0, 1, 0), baseUp, 0.6f));
	glm::vec3 camRight = glm::normalize(glm::cross(aimFwd, camUp));
	glm::vec3 trueUp = glm::cross(camRight, aimFwd);

	if (!wizard.isRiding) {
		if (lastViewMode == VIEW_FIRST_PERSON) {
			return headPos + aimFwd * 1.15f + camRight * 0.06f - trueUp * 0.10f;
		}
		// 步行俯瞰/跟随视角下，金色飞贼稳稳悬浮在巫师伸出的右手掌心位置
		glm::vec3 fwdH(sinf(wizard.yaw), 0.0f, cosf(wizard.yaw));
		glm::vec3 rightH(-cosf(wizard.yaw), 0.0f, sinf(wizard.yaw));
		return wizard.pos + fwdH * 0.52f + rightH * 0.24f + glm::vec3(0.0f, 1.24f, 0.0f);
	}
	if (lastViewMode == VIEW_THIRD_PERSON) {
		return headPos + aimFwd * 1.10f + camRight * 0.42f - trueUp * 0.06f;
	}
	return headPos + aimFwd * 1.42f + camRight * 0.08f - trueUp * 0.10f;
}

bool QuidditchScene::isSnitchAimLocked() const
{
	if (!wizard.isRiding || snitch.phase != SNITCH_FLYING) return false;
	glm::vec3 wPos, headPos, aimFwd, baseUp;
	float wYaw = 0.0f;
	getWizardCameraBasis(wPos, wYaw, headPos, aimFwd, baseUp);
	glm::vec3 toS = snitch.pos - headPos;
	float dist = glm::length(toS);
	if (dist < 0.1f) return true;
	// 收紧飞来咒射程（32m 内）与精准准星锁定锥角（5.2°），提升追逐与瞄准挑战感
	if (dist > 32.0f) return false;
	if (dist <= 2.2f) return true;
	float cosAng = glm::dot(aimFwd, toS / dist);
	return cosAng >= cosf(glm::radians(5.2f));
}

bool QuidditchScene::isCatchBannerActive() const
{
	return snitch.phase == SNITCH_CAUGHT && snitch.caughtTimer < 4.0f;
}

float QuidditchScene::getCatchBannerAlpha() const
{
	if (!isCatchBannerActive()) return 0.0f;
	float t = snitch.caughtTimer;
	if (t < 0.25f) return t / 0.25f;
	if (t < 3.05f) return 1.0f;
	return glm::clamp(1.0f - (t - 3.05f) / 0.95f, 0.0f, 1.0f);
}

float QuidditchScene::getCatchBannerScale() const
{
	if (!isCatchBannerActive()) return 1.0f;
	float t = snitch.caughtTimer;
	if (t < 0.28f) {
		float u = t / 0.28f;
		return 0.80f + 0.24f * sinf(u * (float)M_PI * 0.65f);
	}
	return 1.0f;
}

void QuidditchScene::castAccioSnitch(ViewMode viewMode)
{
	if (!wizard.isRiding) return;
	if (spell.cooldown > 0.0f) return;

	glm::vec3 wPos, headPos, aimFwd, baseUp;
	float wYaw = 0.0f;
	getWizardCameraBasis(wPos, wYaw, headPos, aimFwd, baseUp);
	glm::vec3 wandTip = getWandTipWorldPos(viewMode);

	spell.castAnim   = 0.48f;
	spell.flashTimer = 0.38f;
	spell.cooldown   = 0.32f;
	soundEngine.playSpellAttack(0.95f);

	if (isSnitchAimLocked()) {
		spell.didHit        = true;
		spell.beamTarget    = snitch.pos;
		spell.hitBurstPos   = snitch.pos;
		spell.hitBurstTimer = 0.48f;

		snitch.phase        = SNITCH_PULLING;
		snitch.demoHold     = false;
		snitch.pullStartPos = snitch.pos;
		snitch.pullProgress = 0.0f;

		spellVfx.spawnCastBurst(wandTip, aimFwd, snitch.pos, true);
		spellVfx.spawnImpactBurst(snitch.pos, false);
		std::cout << "[飞来咒] 蓝白魔咒精准锁中金色飞贼！白色牵引线正将其拉至面前..." << std::endl;
	}
	else {
		spell.didHit     = false;
		spell.beamTarget = headPos + aimFwd * 36.0f;
		spellVfx.spawnCastBurst(wandTip, aimFwd, spell.beamTarget, false);
		std::cout << "[飞来咒] 挥杖射出蓝白魔咒！（需追近至 32m 内并用中心准星精准锁定飞贼）" << std::endl;
	}
}

void QuidditchScene::toggleDemoCatchSnitch()
{
	if (snitch.phase != SNITCH_CAUGHT) {
		glm::vec3 catchSpot = getCatchDisplayPos();
		snitch.phase        = SNITCH_CAUGHT;
		snitch.demoHold     = true;
		snitch.pos          = catchSpot;
		snitch.caughtTimer  = 0.0f;
		snitch.catchCount++;
		spell.hitBurstPos   = catchSpot;
		spell.hitBurstTimer = 0.50f;
		spellVfx.spawnImpactBurst(catchSpot, true);
		std::cout << "========================================================" << std::endl;
		std::cout << "  ✦ [演示捕获] 金色飞贼已落入手中！（再次按 X 键即可放飞自由移动）" << std::endl;
		std::cout << "========================================================" << std::endl;
	}
	else {
		snitch.phase    = SNITCH_FLYING;
		snitch.demoHold = false;
		snitch.trajTime += 3.2f;
		spellVfx.spawnImpactBurst(snitch.pos, true);
		std::cout << "[演示放飞] 金色飞贼已重新放飞，恢复自由高速穿梭！" << std::endl;
	}
}

void QuidditchScene::update(float dt, const ControlInput& in, ViewMode viewMode)
{
	elapsedTime += dt;
	lastViewMode = viewMode;

	// 1. 调节白天/黄昏太阳方位与仰角（T/Y 键，实时联动整场 Shadow Map 阴影与天空云霞！）
	if (skyMode != 2 && in.sunAdj != 0.0f) {
		sunAzimuth += in.sunAdj * 0.75f * dt;
		sunElevation = 0.18f + 0.34f * (0.5f + 0.5f * sin(sunAzimuth * 0.7f));
	}

	// 鼠标转向侧倾速率自然衰减
	wizard.mouseBankVel *= exp(-7.5f * dt);

	// 2. 更新巫师（步行 / 骑扫帚）
	if (!wizard.isRiding) {
		float walkSpd = in.sprint ? 8.2f : 4.8f;
		glm::vec3 fwd(sin(wizard.yaw), 0.0f, cos(wizard.yaw));
		glm::vec3 left(cos(wizard.yaw), 0.0f, -sin(wizard.yaw));
		glm::vec3 moveVec(0.0f);

		if (in.mouseSteer) {
			// 第一视角步行：鼠标控向，WASD 前后左右平移步行
			moveVec = fwd * in.forward + left * in.turn;
			if (glm::length(moveVec) > 1.0f) moveVec = glm::normalize(moveVec);
		}
		else {
			// 俯瞰/跟随/看台步行：A/D 转向，W/S 前进后退
			wizard.yaw += in.turn * 2.0f * dt;
			fwd = glm::vec3(sin(wizard.yaw), 0.0f, cos(wizard.yaw));
			moveVec = fwd * in.forward;
		}

		float targetSpeed = glm::length(moveVec) * walkSpd;
		float k = 1.0f - exp(-10.0f * dt);
		wizard.currentSpeed += (targetSpeed - wizard.currentSpeed) * k;

		glm::vec3 prevPos = wizard.pos;
		if (glm::length(moveVec) > 0.01f) {
			wizard.pos += glm::normalize(moveVec) * (wizard.currentSpeed * dt);
		}
		// 步行实体碰撞：在草坪与东西桥面行走，护坎阻挡防止跌落深沟；若已在深沟内降落则可在深沟石板底面绕场步行
		resolveCollisions(wizard.pos, prevPos, 0.55f, false);
		wizard.pos.x = glm::clamp(wizard.pos.x, -165.0f, 165.0f);
		wizard.pos.z = glm::clamp(wizard.pos.z, -140.0f, 140.0f);

		float wantRun = (in.sprint && fabsf(wizard.currentSpeed) > 5.0f) ? 1.0f : 0.0f;
		wizard.runBlend += (wantRun - wizard.runBlend) * (1.0f - expf(-7.5f * dt));
		if (fabsf(wizard.currentSpeed) > 0.15f) {
			wizard.walkPhase += fabsf(wizard.currentSpeed) * (1.80f - 0.25f * wizard.runBlend) * dt;
		}
		wizard.pitch = 0.0f;
		wizard.roll = 0.0f;
		wizard.leanAngle = (in.sprint && in.forward > 0.0f) ? glm::radians(8.0f) : 0.0f;

		// 地面扫帚独立交互控制：旋转、缩放与飞来咒
		broom.yaw += in.broomRot * 2.2f * dt;
		broom.scale = glm::clamp(broom.scale + in.broomScale * 0.9f * dt, 0.7f, 1.8f);

		if (broom.summoning) {
			glm::vec3 dest = wizard.pos + fwd * 2.3f + glm::vec3(0.0f, 0.74f, 0.0f);
			glm::vec3 diff = dest - broom.pos;
			float d = glm::length(diff);
			if (d < 0.25f) {
				broom.pos = dest;
				broom.yaw = wizard.yaw;
				broom.summoning = false;
				std::cout << "[飞来咒] 光轮 2000 已悬停在面前，按 F 键骑乘起飞！" << std::endl;
			}
			else {
				float flySpd = 18.0f;
				broom.pos += (diff / d) * glm::min(d, flySpd * dt);
				broom.pos.y = 0.74f + glm::min(d * 0.22f, 2.4f);
				broom.yaw = atan2(diff.x, diff.z);
			}
		}

		bool nearNow = (horizontalDistToBroom() <= 3.6f);
		if (nearNow && !wizard.wasNearBroom) {
			std::cout << "[提示] 已靠近光轮 2000！按 F 键骑上扫帚起飞（J/K 旋转，[/] 缩放）。" << std::endl;
		}
		wizard.wasNearBroom = nearNow;
	}
	else {
		// Q/E 调速功能已移除，按住 E 触发高速冲刺加速
		broom.scale = glm::clamp(broom.scale + in.broomScale * 0.9f * dt, 0.7f, 1.8f);

		// 若不在鼠标控向视角，保留 A/D 键盘辅助转向；在第一视角/跟飞时由鼠标直接控向、A/D 左右侧飞
		float strafeInput = 0.0f;
		if (in.mouseSteer) {
			strafeInput = in.turn;
		}
		else {
			wizard.yaw += in.turn * 1.65f * dt;
		}

		// 第一视角鼠标指向的精确 3D 飞行方向向量（抬头向上飞、低头向下俯冲）
		glm::vec3 aimFwd(cos(wizard.aimPitch) * sin(wizard.yaw),
						 sin(wizard.aimPitch),
						 cos(wizard.aimPitch) * cos(wizard.yaw));
		glm::vec3 aimLeft(cos(wizard.yaw), 0.0f, -sin(wizard.yaw));

		float activeSpeed = in.sprint ? maxWizardSpeed() : wizard.baseSpeed;

		float fwdInput = in.forward;
		if (in.sprint && fwdInput == 0.0f && strafeInput == 0.0f) fwdInput = 1.0f;

		// 沿鼠标视线方向前后飞 + 左右侧飞
		glm::vec3 desiredDir = aimFwd * fwdInput + aimLeft * (strafeInput * 0.75f);
		float dirLen = glm::length(desiredDir);
		float targetSpeed = (dirLen > 0.01f) ? activeSpeed * glm::min(dirLen, 1.0f) : 0.0f;

		float kSpeed = 1.0f - exp(-5.2f * dt);
		float kPitch = 1.0f - exp(-11.0f * dt);
		float kAtt   = 1.0f - exp(-8.0f * dt);
		wizard.currentSpeed += (targetSpeed - wizard.currentSpeed) * kSpeed;

		glm::vec3 prevFlyPos = wizard.pos;
		if (dirLen > 0.01f) {
			wizard.pos += (desiredDir / dirLen) * (wizard.currentSpeed * dt);
		}
		// 保留 Space / C 额外竖直升降微调
		float climbSpeed = in.sprint ? 14.0f : 9.0f;
		wizard.pos.y += in.vertical * climbSpeed * dt;

		// 扫帚俯仰角紧贴鼠标视线俯仰（-aimPitch 让扫帚前端随抬头向上翘起），转弯与侧飞自然压弯侧倾
		float extraPitch = -in.vertical * glm::radians(12.0f);
		float targetPitch = -wizard.aimPitch + extraPitch;
		float targetRoll  = glm::clamp(-strafeInput * glm::radians(20.0f)
									 - (!in.mouseSteer ? in.turn * glm::radians(22.0f) : 0.0f)
									 - wizard.mouseBankVel * 0.36f,
									 glm::radians(-28.0f), glm::radians(28.0f));
		wizard.pitch += (targetPitch - wizard.pitch) * kPitch;
		wizard.roll  += (targetRoll  - wizard.roll)  * kAtt;

		float speedRatio = glm::clamp((wizard.currentSpeed - 4.0f) / (maxWizardSpeed() - 4.0f), 0.0f, 1.0f);
		float targetLean = glm::radians(26.0f + 20.0f * speedRatio);
		wizard.leanAngle += (targetLean - wizard.leanAngle) * kAtt;

		wizard.pos.x = glm::clamp(wizard.pos.x, -165.0f, 165.0f);
		wizard.pos.z = glm::clamp(wizard.pos.z, -140.0f, 140.0f);

		// R(+1) 前滚翻 / Q(-1) 后滚翻特技仅保留于第一视角，切换至跟随视角时立即取消翻滚
		if (wizard.flipCooldown > 0.0f) wizard.flipCooldown = glm::max(0.0f, wizard.flipCooldown - dt);
		if (viewMode != VIEW_FIRST_PERSON && wizard.flipDir != 0) {
			wizard.flipDir   = 0;
			wizard.flipTimer = 0.0f;
		}
		if (wizard.flipDir != 0) {
			wizard.flipTimer += dt;
			float u = glm::clamp(wizard.flipTimer / BROOM_FLIP_DURATION, 0.0f, 1.0f);
			float pulse = sinf(u * (float)M_PI);
			if (wizard.flipDir > 0) {
				wizard.pos += aimFwd * (8.0f * pulse * dt) + glm::vec3(0.0f, 1.7f * cosf(u * (float)M_PI) * dt, 0.0f);
			}
			else {
				wizard.pos += glm::vec3(0.0f, 5.8f * pulse * dt, 0.0f) - aimFwd * (4.7f * pulse * dt);
			}
			if (wizard.flipTimer >= BROOM_FLIP_DURATION) {
				wizard.flipDir = 0;
				wizard.flipTimer = 0.0f;
			}
		}

		// 两轮迭代 3D 实体碰撞：防穿廊道石壁/拱门/横梁/木天桥/看台/高塔，深沟内 360° 全封闭无地下出口
		for (int iter = 0; iter < 2; iter++) {
			resolveCollisions(wizard.pos, prevFlyPos, 0.92f, true);
		}
	}

	// 3. 魔杖施法动作与蓝白闪光特效计时衰减
	if (spell.castAnim      > 0.0f) spell.castAnim      = glm::max(0.0f, spell.castAnim      - dt);
	if (spell.flashTimer    > 0.0f) spell.flashTimer    = glm::max(0.0f, spell.flashTimer    - dt);
	if (spell.hitBurstTimer > 0.0f) spell.hitBurstTimer = glm::max(0.0f, spell.hitBurstTimer - dt);
	if (spell.cooldown      > 0.0f) spell.cooldown      = glm::max(0.0f, spell.cooldown      - dt);

	// 4. 金色飞贼状态机：恢复原版高速灵动高频拐弯，并叠加缓慢漂移大范围巡航（可飞出球场外高地山谷！）
	if (snitch.phase == SNITCH_FLYING) {
		snitch.trajTime += dt * 1.75f;
		float t = snitch.trajTime;
		// 缓慢漂移的大范围中心：将飞贼活动域拓宽至球场外围高塔与高地山谷（X±115m, Z±75m），不改变原拐弯频率与疾速手感
		float cx = 54.0f * sinf(elapsedTime * 0.13f);
		float cz = 38.0f * cosf(elapsedTime * 0.10f);
		float cy = 8.5f  * (0.5f + 0.5f * sinf(elapsedTime * 0.15f));

		glm::vec3 prev = snitch.pos;
		glm::vec3 rawPos;
		rawPos.x = cx + 52.0f * sinf(t * 0.42f) + 10.5f * cosf(t * 1.18f);
		rawPos.z = cz + 30.0f * sinf(t * 0.68f + 0.8f) + 6.5f * sinf(t * 1.65f);
		float gy = TriMesh::sampleTerrainHeight(rawPos.x, rawPos.z, FLAT_A, FLAT_B);
		rawPos.y = glm::max(gy + 5.2f, 14.0f + cy + 7.2f * sinf(t * 0.96f) + 2.8f * cosf(t * 2.05f));

		// 对金色飞贼飞行轨迹应用真实 3D 实体避障碰撞，彻底防止飞贼穿入高塔、看台、拱门与球门柱！
		for (int iter = 0; iter < 2; iter++) {
			resolveCollisions(rawPos, prev, 1.40f, true);
		}
		float kSnitch = 1.0f - expf(-14.0f * dt);
		snitch.pos = glm::mix(prev, rawPos, kSnitch);
		resolveCollisions(snitch.pos, prev, 1.40f, true);

		glm::vec3 vel = snitch.pos - prev;
		if (glm::length(vel) > 0.0001f) {
			snitch.yaw = atan2f(vel.x, vel.z);
		}
		snitch.spin += 3.8f * dt;
	}
	else if (snitch.phase == SNITCH_PULLING) {
		snitch.pullProgress += dt / 0.82f;
		glm::vec3 catchSpot = getCatchDisplayPos();
		if (snitch.pullProgress >= 1.0f) {
			snitch.pullProgress = 1.0f;
			snitch.pos          = catchSpot;
			snitch.phase        = SNITCH_CAUGHT;
			snitch.caughtTimer  = 0.0f;
			snitch.catchCount++;
			spell.hitBurstPos   = catchSpot;
			spell.hitBurstTimer = 0.50f;
			spellVfx.spawnImpactBurst(catchSpot, true);
			std::cout << "========================================================" << std::endl;
			std::cout << "  ✦ 捕获金色飞贼！（累计捕获: " << snitch.catchCount << "）" << std::endl;
			std::cout << "========================================================" << std::endl;
		}
		else {
			float p = snitch.pullProgress;
			float ease = p * p * (3.0f - 2.0f * p);
			glm::vec3 basePos = glm::mix(snitch.pullStartPos, catchSpot, ease);
			float wobble = sinf(p * (float)M_PI) * 0.42f;
			glm::vec3 spiral(cosf(p * 18.0f) * wobble, sinf(p * 18.0f) * wobble * 0.65f, 0.0f);
			snitch.pos = basePos + spiral;
			glm::vec3 toCatch = catchSpot - snitch.pos;
			if (glm::length(toCatch) > 0.001f) snitch.yaw = atan2f(toCatch.x, toCatch.z);
			snitch.spin += 9.0f * dt;
		}
	}
	else if (snitch.phase == SNITCH_CAUGHT) {
		snitch.caughtTimer += dt;
		glm::vec3 catchSpot = getCatchDisplayPos();
		float hover = 0.045f * sinf(elapsedTime * 7.0f);
		snitch.pos = catchSpot + glm::vec3(0.0f, hover, 0.0f);
		snitch.yaw = wizard.yaw + (float)M_PI + 0.35f * sinf(elapsedTime * 3.0f);
		snitch.spin += 4.5f * dt;

		if (!snitch.demoHold && snitch.caughtTimer >= 4.2f) {
			snitch.phase = SNITCH_FLYING;
			snitch.trajTime += 4.5f;
			std::cout << "[金色飞贼] 金色飞贼再次振翅冲向球场与外围山谷上空！" << std::endl;
		}
	}

	// 5. 更新《霍格沃茨之遗》风格加法 HDR 魔咒粒子与光迹系统
	glm::vec3 tipNow = wizard.isRiding ? getWandTipWorldPos(viewMode) : snitch.pos;
	spellVfx.update(dt, tipNow, wizard.isRiding && spell.castAnim > 0.08f,
					wizard.isRiding && snitch.phase == SNITCH_PULLING, snitch.pos);

	// 6. 更新实时柔和飞行风声（按住 E 加速或高速御帚飞行时清晰听见温润呼啸风声）
	if (wizard.isRiding) {
		float spd = fabsf(wizard.currentSpeed);
		float spdNorm = glm::clamp((spd - 3.0f) / (maxWizardSpeed() - 3.0f), 0.0f, 1.0f);
		float sprintFloor = in.sprint ? 0.55f : 0.0f;
		float gain = glm::clamp(glm::max(powf(spdNorm, 0.90f) * 0.85f, sprintFloor)
								+ (in.sprint ? 0.25f * spdNorm : 0.0f), 0.0f, 1.0f);
		soundEngine.setWindParams(gain, glm::max(spdNorm, in.sprint ? 0.65f : 0.0f),
								  viewMode == VIEW_FIRST_PERSON);
	}
	else {
		soundEngine.setWindParams(0.0f, 0.0f, false);
	}
}

glm::mat4 QuidditchScene::getWizardRidingBaseMatrix() const
{
	float bob = (wizard.flipDir != 0) ? 0.0f : 0.06f * sin(elapsedTime * 3.1f);
	float flipAngle = 0.0f;
	if (wizard.flipDir != 0) {
		float u = glm::clamp(wizard.flipTimer / BROOM_FLIP_DURATION, 0.0f, 1.0f);
		float s = u * u * (3.0f - 2.0f * u);
		flipAngle = (float)wizard.flipDir * s * (2.0f * (float)M_PI);
	}
	glm::mat4 m(1.0f);
	m = glm::translate(m, wizard.pos + glm::vec3(0.0f, bob, 0.0f));
	m = glm::rotate(m, wizard.yaw,   glm::vec3(0.0f, 1.0f, 0.0f));
	m = glm::rotate(m, wizard.pitch + flipAngle, glm::vec3(1.0f, 0.0f, 0.0f));
	m = glm::rotate(m, wizard.roll,  glm::vec3(0.0f, 0.0f, 1.0f));
	return m;
}

void QuidditchScene::getWizardCameraBasis(glm::vec3& outPos, float& outYaw,
										  glm::vec3& outHeadPos, glm::vec3& outForward, glm::vec3& outUp) const
{
	outPos = wizard.pos;
	outYaw = wizard.yaw;
	// 鼠标第一视角精确 3D 视线向量
	glm::vec3 aimFwd(cos(wizard.aimPitch) * sin(wizard.yaw),
					 sin(wizard.aimPitch),
					 cos(wizard.aimPitch) * cos(wizard.yaw));
	if (wizard.isRiding) {
		glm::mat4 base = getWizardRidingBaseMatrix();
		// 贴合前倾骑乘姿态的真实眼高，同时让正下方的光轮 2000 木柄清晰入画作为飞行参照物
		outHeadPos = glm::vec3(base * glm::vec4(0.0f, 0.72f, 0.08f, 1.0f));
		glm::vec3 localUp = glm::normalize(glm::vec3(base * glm::vec4(0.0f, 1.0f, 0.0f, 0.0f)));
		if (wizard.flipDir != 0) {
			// A 方案：前后滚翻时第一视角随巫师头部真实完成 360° 空翻回正
			outForward = glm::normalize(glm::vec3(base * glm::vec4(0.0f, 0.0f, 1.0f, 0.0f)));
			outUp      = localUp;
		}
		else {
			outForward = glm::normalize(aimFwd);
			outUp      = glm::normalize(glm::mix(glm::vec3(0.0f, 1.0f, 0.0f), localUp, 0.6f));
		}
	}
	else {
		float stepBob = (fabsf(wizard.currentSpeed) > 0.15f) ? 0.04f * fabsf(sin(wizard.walkPhase)) : 0.0f;
		glm::vec3 fwdH(sin(wizard.yaw), 0.0f, cos(wizard.yaw));
		outHeadPos = wizard.pos + glm::vec3(0.0f, 1.66f + stepBob, 0.0f) + fwdH * 0.16f;
		outForward = glm::normalize(aimFwd);
		outUp      = glm::vec3(0.0f, 1.0f, 0.0f);
	}
}

// ---------------------------------------------------------------------
// 电影级苏格兰高地大气光照配置（线性 HDR 物理强度）
// ---------------------------------------------------------------------
LightingState QuidditchScene::buildLighting() const
{
	LightingState L;
	L.skyMode = skyMode;
	float flicker = 0.95f + 0.04f * sinf(elapsedTime * 2.6f) + 0.015f * cosf(elapsedTime * 5.8f);

	if (skyMode == 0) {
		// 0. 苏格兰高地晴朗白昼（还原《场景素材.mp4》明澈晴空与饱满四学院挂毯色彩）
		float dayElev = glm::max(sunElevation + 0.42f, 0.58f);
		L.sunDir = glm::normalize(glm::vec3(
			cosf(dayElev) * cosf(sunAzimuth),
			sinf(dayElev),
			cosf(dayElev) * sinf(sunAzimuth)));
		L.sunColor      = glm::vec3(3.55f, 3.35f, 3.05f);
		L.skyAmbient    = glm::vec3(0.42f, 0.50f, 0.64f);
		L.groundAmbient = glm::vec3(0.18f, 0.21f, 0.16f);
		L.fireOn        = false;
		L.fireColor     = glm::vec3(0.0f);
		L.fogColor      = glm::vec3(0.54f, 0.65f, 0.75f);
		L.fogSunColor   = glm::vec3(0.88f, 0.85f, 0.74f);
		L.fogDensity    = 0.0015f;
		L.exposure      = 1.00f;
	}
	else if (skyMode == 1) {
		// 1. 霍格沃茨魔幻黄昏：低斜琥珀金夕阳 + 冷靛蓝天顶反差 + 温暖火盆点光源
		L.sunDir = glm::normalize(glm::vec3(
			cosf(sunElevation) * cosf(sunAzimuth),
			sinf(sunElevation),
			cosf(sunElevation) * sinf(sunAzimuth)));
		L.sunColor      = glm::vec3(3.40f, 2.05f, 1.05f);
		L.skyAmbient    = glm::vec3(0.24f, 0.27f, 0.44f);
		L.groundAmbient = glm::vec3(0.11f, 0.10f, 0.12f);
		L.fireOn        = true;
		L.fireColor     = glm::vec3(26.0f, 12.0f, 3.4f) * flicker;
		L.fogColor      = glm::vec3(0.17f, 0.15f, 0.22f);
		L.fogSunColor   = glm::vec3(0.55f, 0.30f, 0.16f);
		L.fogDensity    = 0.0022f;
		L.exposure      = 1.12f;
	}
	else {
		// 2. 深邃霍格沃茨星夜（关闭侧边过亮灯火，仅保留四角魔法火盆 + 柔和清冷月光，亮度适中静谧）
		L.sunDir        = glm::normalize(glm::vec3(-0.62f, 0.56f, -0.55f));
		L.sunColor      = glm::vec3(0.65f, 0.84f, 1.25f);
		L.skyAmbient    = glm::vec3(0.105f, 0.155f, 0.255f);
		L.groundAmbient = glm::vec3(0.045f, 0.055f, 0.078f);
		L.fireOn        = true;
		L.fireColor     = glm::vec3(48.0f, 22.0f, 6.2f) * flicker;
		L.fogColor      = glm::vec3(0.042f, 0.070f, 0.118f);
		L.fogSunColor   = glm::vec3(0.10f, 0.15f, 0.24f);
		L.fogDensity    = 0.0026f;
		L.exposure      = 1.34f;
	}

	for (int i = 0; i < 4; i++) {
		L.firePos[i] = MAIN_BRAZIER_POS[i] + glm::vec3(0.0f, 8.2f, 0.0f);
	}
	// 注入施法瞬间的实时动态蓝白/金色点光源，真实照亮魔杖、扫帚柄与周边场景！
	if (wizard.isRiding) {
		spellVfx.getDynamicLight(getWandTipWorldPos(lastViewMode), L.spellLightPos, L.spellLightColor);
	}
	else {
		L.spellLightPos = glm::vec3(0.0f);
		L.spellLightColor = glm::vec3(0.0f);
	}
	return L;
}

void QuidditchScene::draw(SceneRenderer& renderer, ViewMode viewMode) const
{
	bool hideWizardHead = (!renderer.isShadowPass()) && (viewMode == VIEW_FIRST_PERSON);

	if (staticBaked) {
		if (renderer.isShadowPass()) {
			renderer.drawShadowMesh(staticShadowMesh);
		}
		else {
			for (size_t i = 0; i < staticBatches.size(); i++) {
				renderer.drawStaticBatch(staticBatches[i]);
			}
			drawCachedDynamicEnv(renderer);
		}
	}
	else {
		drawTerrainAndPitch(renderer);
		drawWallsAndArches(renderer);
		drawRingCorridor(renderer);
		drawGoalHoops(renderer);
		drawGrandstandsAndTowers(renderer);
		drawFireBraziers(renderer);
		drawForestAndCastle(renderer);
	}

	if (wizard.isRiding) {
		drawWizardOnBroom(renderer, hideWizardHead);
	}
	else {
		drawParkedBroom(renderer);
		drawWizardWalking(renderer, hideWizardHead);
	}
	drawGoldenSnitch(renderer);
}

void QuidditchScene::drawDynamicShadowCasters(SceneRenderer& renderer, ViewMode viewMode) const
{
	bool hideWizardHead = (!renderer.isShadowPass()) && (viewMode == VIEW_FIRST_PERSON);
	if (wizard.isRiding) {
		drawWizardOnBroom(renderer, hideWizardHead);
	}
	else {
		drawParkedBroom(renderer);
		drawWizardWalking(renderer, hideWizardHead);
	}
}

void QuidditchScene::drawCachedDynamicEnv(SceneRenderer& renderer) const
{
	Material matLeavesA(glm::vec3(0.92f, 0.96f, 0.90f), 0.86f, 0.0f, texPineFoliage, glm::vec2(1.0f, 1.0f), SURF_FOLIAGE);
	matLeavesA.windMode = 5;
	Material matLeavesB(glm::vec3(0.84f, 0.90f, 0.82f), 0.88f, 0.0f, texPineFoliage, glm::vec2(1.0f, 1.0f), SURF_FOLIAGE);
	matLeavesB.windMode = 5;
	for (size_t i = 0; i < cachedTreeCanopies.size(); i++) {
		const CachedCanopy& c = cachedTreeCanopies[i];
		glm::vec3 cPos = glm::vec3(c.model[3]) + glm::vec3(0.0f, 10.0f, 0.0f);
		if (!renderer.isSphereVisible(cPos, 18.0f)) continue;
		if (c.variant == 0) renderer.draw(meshTreeLeavesA, c.model, matLeavesA, false);
		else                renderer.draw(meshTreeLeavesB, c.model, matLeavesB, false);
	}

	for (size_t i = 0; i < cachedTowerFlags.size(); i++) {
		const CachedFlagAnchor& fa = cachedTowerFlags[i];
		glm::vec3 fPos = glm::vec3(fa.towerModel * glm::vec4(0.0f, fa.poleY - 1.5f, fa.poleZ, 1.0f));
		if (!renderer.isSphereVisible(fPos, 12.0f)) continue;
		if (fa.isHero) {
			Material matHeroFlag(glm::vec3(0.98f, 0.97f, 0.95f), 0.78f, 0.0f,
								 texHouseCrest[fa.house], glm::vec2(1.0f, 1.0f), SURF_CLOTH);
			matHeroFlag.isFlag = true;
			float gentleYaw = glm::radians(6.5f * sinf(elapsedTime * 1.15f + fa.towerIdx * 1.1f));
			glm::mat4 mFlagRoot = glm::translate(fa.towerModel, glm::vec3(0.0f, fa.poleY - 3.05f, fa.poleZ));
			mFlagRoot = glm::rotate(mFlagRoot, gentleYaw, glm::vec3(0.0f, 1.0f, 0.0f));
			mFlagRoot = glm::scale(mFlagRoot, glm::vec3(8.4f, 5.6f, 8.4f));
			renderer.draw(meshHouseFlag, mFlagRoot, matHeroFlag, false);
		}
		else {
			Material matTipFlag(HOUSE_PRIMARY[fa.house], 0.80f, 0.0f, texPennant, glm::vec2(1.0f, 1.0f), SURF_CLOTH);
			matTipFlag.windMode = 3;
			glm::mat4 mTipF = glm::translate(fa.towerModel, glm::vec3(0.0f, fa.poleY - 0.45f, fa.poleZ));
			mTipF = glm::rotate(mTipF, (float)M_PI * 0.5f + glm::radians(8.0f * sinf(elapsedTime * 1.6f + fa.towerIdx)), glm::vec3(0.0f, 1.0f, 0.0f));
			mTipF = glm::scale(mTipF, glm::vec3(1.1f, 3.6f, 1.0f));
			renderer.draw(meshPennant, mTipF, matTipFlag, false);
		}
	}

	Material matLeadedGlass(
		(skyMode == 0) ? glm::vec3(0.14f, 0.18f, 0.25f) : glm::vec3(0.76f, 0.50f, 0.20f),
		0.22f, 0.05f);
	matLeadedGlass.emissive = (skyMode == 0) ? glm::vec3(0.0f)
		: ((skyMode == 1) ? glm::vec3(0.48f, 0.28f, 0.09f) : glm::vec3(0.78f, 0.45f, 0.14f));
	for (size_t i = 0; i < cachedPavilionGlass.size(); i++) {
		renderer.draw(meshCube, cachedPavilionGlass[i], matLeadedGlass, false);
	}

	Material matEmber(glm::vec3(0.24f, 0.08f, 0.03f), 0.88f, 0.0f);
	matEmber.emissive = (skyMode == 0) ? glm::vec3(0.45f, 0.18f, 0.06f)
		: ((skyMode == 1) ? glm::vec3(0.90f, 0.34f, 0.10f) : glm::vec3(1.15f, 0.44f, 0.14f));
	for (size_t i = 0; i < cachedTorchEmbers.size(); i++) {
		if (!renderer.isSphereVisible(glm::vec3(cachedTorchEmbers[i][3]), 3.0f)) continue;
		renderer.draw(meshSphere, cachedTorchEmbers[i], matEmber, false);
	}

	Material matFlame(glm::vec3(0.96f, 0.62f, 0.28f), 0.90f, 0.0f, 0, glm::vec2(1.0f), SURF_FLAME);
	matFlame.receiveShadow = false;
	matFlame.emissive = (skyMode == 0) ? glm::vec3(0.52f)
		: ((skyMode == 1) ? glm::vec3(0.76f) : glm::vec3(0.88f));
	for (size_t i = 0; i < cachedTorchFlames.size(); i++) {
		if (!renderer.isSphereVisible(glm::vec3(cachedTorchFlames[i][3]), 4.5f)) continue;
		renderer.draw(meshTorchFlame, cachedTorchFlames[i], matFlame, false);
	}
}

void QuidditchScene::drawSpellVfx(const glm::mat4& view, const glm::mat4& proj, const glm::vec3& eye, ViewMode viewMode)
{
	glm::vec3 wandTip = wizard.isRiding ? getWandTipWorldPos(viewMode) : snitch.pos;
	spellVfx.draw(view, proj, eye, elapsedTime, wandTip,
				  wizard.isRiding && isSnitchAimLocked(),
				  wizard.isRiding && snitch.phase == SNITCH_PULLING, snitch.pos);
}

// ---------------------------------------------------------------------
// 1. 起伏苏格兰高地山谷地形 + 专业剪草条纹魁地奇草坪 + 围墙边缘立体草丛 + 苏格兰黑湖
// ---------------------------------------------------------------------
void QuidditchScene::drawTerrainAndPitch(SceneRenderer& renderer) const
{
	Material matTerrain(glm::vec3(0.88f, 0.90f, 0.86f), 0.90f, 0.0f, texGrass, glm::vec2(1.0f), SURF_TERRAIN);
	renderer.draw(meshTerrain, glm::mat4(1.0f), matTerrain, false);
	renderer.draw(meshOuterApron, glm::mat4(1.0f), matTerrain, false);

	Material matPitch(glm::vec3(0.92f, 0.95f, 0.90f), 0.88f, 0.0f, texPitch, glm::vec2(1.0f), SURF_PITCH);
	glm::mat4 mPitch = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.02f, 0.0f));
	mPitch = glm::scale(mPitch, glm::vec3(PITCH_A, 1.0f, PITCH_B));
	renderer.draw(meshDisk, mPitch, matPitch, false);

	// 球场外围下沉 6.5m 深沟环形廊道石板路面（柔和哑光砖面，开灯不晃眼）
	Material matCorrFloor(glm::vec3(0.74f, 0.73f, 0.70f), 0.94f, 0.0f, texCorridorFloor, glm::vec2(1.0f), SURF_STONE);
	renderer.draw(meshCorridorFloor, glm::mat4(1.0f), matCorrFloor, false);

	// 城堡峭壁正前方的苏格兰黑湖水面（动态风纹 + 菲涅耳天光 + 城堡烛光粼粼倒影）
	if (!renderer.isShadowPass()) {
		Material matWater(glm::vec3(0.18f, 0.25f, 0.30f), 0.09f, 0.05f, 0, glm::vec2(1.0f), SURF_WATER);
		matWater.receiveShadow = false;
		glm::mat4 mLake = glm::translate(glm::mat4(1.0f), glm::vec3(-28.0f, -1.65f, -124.0f));
		mLake = glm::scale(mLake, glm::vec3(96.0f, 1.0f, 36.0f));
		renderer.draw(meshDisk, mLake, matWater, false);
	}

	// 精致草叶纹理立体草丛簇：沿石砌围墙根部（128 丛）与 6 根门柱基座点缀，带轻微风摆
	if (!renderer.isShadowPass()) {
		Material matTuftA(glm::vec3(0.88f, 0.94f, 0.84f), 0.90f, 0.0f, texGrassBlade, glm::vec2(1.0f), SURF_FOLIAGE);
		matTuftA.windMode = 4;
		Material matTuftB(glm::vec3(0.98f, 1.00f, 0.90f), 0.90f, 0.0f, texGrassBlade, glm::vec2(1.0f), SURF_FOLIAGE);
		matTuftB.windMode = 4;
		const int wallTufts = 128;
		for (int i = 0; i < wallTufts; i++) {
			float ang = 2.0f * (float)M_PI * i / wallTufts + 0.025f * sinf(i * 3.1f);
			// 避开东西两座过沟木桥出口
			if (fabsf(sinf(ang)) < 0.145f) continue;
			float inset = (i % 3 == 0) ? 0.36f : 0.14f;
			float gx = (PITCH_A - inset) * cosf(ang);
			float gz = (PITCH_B - inset) * sinf(ang);
			float s  = 0.78f + 0.56f * (0.5f + 0.5f * sinf(i * 4.7f));
			glm::mat4 mG = glm::translate(glm::mat4(1.0f), glm::vec3(gx, 0.0f, gz));
			mG = glm::rotate(mG, i * 1.37f, glm::vec3(0.0f, 1.0f, 0.0f));
			mG = glm::scale(mG, glm::vec3(s * 1.15f, s * 1.02f, s * 1.15f));
			renderer.draw(meshGrassTuft, mG, (i % 3 == 0) ? matTuftB : matTuftA, false);
		}
		// 6 座球门柱基座旁的多簇细密野草
		const float zPos[3] = { -11.0f, 0.0f, 11.0f };
		for (int side = -1; side <= 1; side += 2) {
			for (int k = 0; k < 3; k++) {
				for (int j = 0; j < 4; j++) {
					float a = j * 1.57f + k * 0.9f + (side > 0 ? 0.4f : 1.7f);
					float r = 1.08f + 0.25f * (j % 2);
					float gx = side * 58.0f + cosf(a) * r;
					float gz = zPos[k] + sinf(a) * r;
					glm::mat4 mG = glm::translate(glm::mat4(1.0f), glm::vec3(gx, 0.01f, gz));
					mG = glm::rotate(mG, a, glm::vec3(0.0f, 1.0f, 0.0f));
					mG = glm::scale(mG, glm::vec3(0.84f, 0.76f, 0.84f));
					renderer.draw(meshGrassTuft, mG, (j % 2 == 0) ? matTuftA : matTuftB, false);
				}
			}
		}
	}
}

// ---------------------------------------------------------------------
// 2. 草坪低矮石护坎 + 7 米下沉深沟石砌挡土内壁（采用新瓷砖素材）+ 东西双贯通拱门与过沟天桥
// ---------------------------------------------------------------------
void QuidditchScene::drawWallsAndArches(SceneRenderer& renderer) const
{
	const int segs = 80;
	float wa = PITCH_A + 0.95f, wb = PITCH_B + 0.95f;
	Material matCap(glm::vec3(0.60f, 0.61f, 0.64f), 0.88f, 0.02f, texSlate, glm::vec2(2.0f, 0.45f), SURF_STONE);
	Material matPilaster(glm::vec3(0.75f, 0.74f, 0.72f), 0.93f, 0.0f, texStone, glm::vec2(1.0f, 2.0f), SURF_STONE);
	Material matTimber(glm::vec3(0.56f, 0.44f, 0.34f), 0.82f, 0.0f, texWood, glm::vec2(2.0f, 1.0f), SURF_WOOD);
	Material matDarkWood(glm::vec3(0.42f, 0.32f, 0.24f), 0.84f, 0.0f, texWood, glm::vec2(1.5f, 1.0f), SURF_WOOD);

	for (int i = 0; i < segs; i++) {
		bool isMainGate = (i == 0 || i == segs - 1 || i == segs / 2 - 1 || i == segs / 2);

		float a0 = 2.0f * (float)M_PI * i / segs;
		float a1 = 2.0f * (float)M_PI * (i + 1) / segs;
		glm::vec3 p0(wa * cosf(a0), 0.0f, wb * sinf(a0));
		glm::vec3 p1(wa * cosf(a1), 0.0f, wb * sinf(a1));
		glm::vec3 mid = (p0 + p1) * 0.5f;
		glm::vec3 dir = p1 - p0;
		float segLen = glm::length(dir);
		glm::vec3 tang = dir / segLen;
		float chordAng = atan2f(tang.x, tang.z);

		glm::mat4 base(1.0f);
		base = glm::translate(base, mid);
		base = glm::rotate(base, chordAng, glm::vec3(0.0f, 1.0f, 0.0f));

		float len = segLen + 0.24f;
		float uRep = glm::max(1.0f, roundf(segLen / 2.6f));
		Material matWall(glm::vec3(0.76f, 0.75f, 0.73f), 0.93f, 0.0f, texStone, glm::vec2(uRep, 3.0f), SURF_STONE);

		if (isMainGate) {
			// 东西门桥头下方的石砌护坡挡墙（仅砌至桥面标高 y = -0.02f，上方完全敞开供通行）
			glm::mat4 mSub = glm::translate(base, glm::vec3(0.0f, -3.36f, 0.0f));
			mSub = glm::scale(mSub, glm::vec3(1.30f, 6.68f, len));
			renderer.draw(meshCube, mSub, matWall, true);
			continue;
		}

		// 加高至 +3.40m 的厚重石砌内围墙（从 -6.70m 深沟底部直起，高于旧版 2.80m 围墙）
		glm::mat4 mW = glm::translate(base, glm::vec3(0.0f, -1.65f, 0.0f));
		mW = glm::scale(mW, glm::vec3(1.30f, 10.10f, len));
		renderer.draw(meshCube, mW, matWall, true);

		// 顶部厚石板压顶（y ∈ [3.40, 3.72]）
		glm::mat4 mC = glm::translate(base, glm::vec3(0.0f, 3.56f, 0.0f));
		mC = glm::scale(mC, glm::vec3(1.66f, 0.32f, len + 0.04f));
		renderer.draw(meshCube, mC, matCap, true);

		// 每隔 4 段沿深沟与球场侧增加加高垂直石砌扶壁墩（y ∈ [-6.65, +3.70]）
		Material matPilHigh(glm::vec3(0.75f, 0.74f, 0.72f), 0.93f, 0.0f, texStone, glm::vec2(1.0f, 3.0f), SURF_STONE);
		if (i % 4 == 2) {
			glm::mat4 mPil = glm::translate(base, glm::vec3(0.0f, -1.475f, 0.0f));
			mPil = glm::scale(mPil, glm::vec3(1.68f, 10.35f, 0.96f));
			renderer.draw(meshCube, mPil, matPilHigh, true);
		}
	}

	// 东西两座宏伟哥特石砌拱门（架于外圈台缘）+ 跨过 6.5m 深沟的木构石墩入场天桥（桥下全空可从深沟飞穿！）
	Material matArch(glm::vec3(0.76f, 0.75f, 0.73f), 0.92f, 0.0f, texStone, glm::vec2(2.0f, 2.0f), SURF_STONE);
	Material matPier(glm::vec3(0.74f, 0.73f, 0.71f), 0.93f, 0.0f, texStone, glm::vec2(1.0f, 2.0f), SURF_STONE);
	for (int side = -1; side <= 1; side += 2) {
		glm::mat4 mArch(1.0f);
		mArch = glm::translate(mArch, glm::vec3(side * 77.4f, 0.0f, 0.0f));
		mArch = glm::rotate(mArch, (float)M_PI * 0.5f, glm::vec3(0.0f, 1.0f, 0.0f));
		renderer.draw(meshArch, mArch, matArch, true);

		glm::mat4 mTop = glm::translate(mArch, glm::vec3(0.0f, 11.7f, 0.0f));
		mTop = glm::scale(mTop, glm::vec3(13.2f, 0.62f, 6.2f));
		renderer.draw(meshCube, mTop, matCap, true);

		// 拱门两侧石墩基脚紧贴外圈封闭石墙向下扎入深沟底面 (-6.65f)，中心通道宽阔不突兀突出
		for (int pz = -1; pz <= 1; pz += 2) {
			glm::mat4 mFoot = glm::translate(glm::mat4(1.0f), glm::vec3(side * 76.8f, -3.30f, pz * 5.0f));
			mFoot = glm::scale(mFoot, glm::vec3(1.8f, 6.70f, 2.5f));
			renderer.draw(meshCube, mFoot, matPier, true);
		}

		// 横跨深沟的东西主入场木桥（顶面 y = +0.03f，桥底 y = -0.39f，下方留出 6.1m 净空！）
		glm::mat4 mDeck = glm::translate(glm::mat4(1.0f), glm::vec3(side * 73.8f, -0.18f, 0.0f));
		mDeck = glm::scale(mDeck, glm::vec3(7.4f, 0.42f, 7.0f));
		renderer.draw(meshCube, mDeck, matTimber, true);

		for (int rz = -1; rz <= 1; rz += 2) {
			glm::mat4 mRail = glm::translate(glm::mat4(1.0f), glm::vec3(side * 73.8f, 0.92f, rz * 3.38f));
			mRail = glm::scale(mRail, glm::vec3(7.4f, 0.16f, 0.18f));
			renderer.draw(meshCube, mRail, matDarkWood, false);
			for (int p = -1; p <= 1; p++) {
				glm::mat4 mPost = glm::translate(glm::mat4(1.0f), glm::vec3(side * 73.8f + p * 3.1f, 0.54f, rz * 3.38f));
				mPost = glm::scale(mPost, glm::vec3(0.24f, 1.04f, 0.24f));
				renderer.draw(meshCube, mPost, matDarkWood, false);
			}
		}
	}
}

// ---------------------------------------------------------------------
// 2B. 下沉 6.5m 深邃 360° 环形廊道（高架木天桥 + 露天横梁 + 8 座沟底石拱 + 挂旗油灯）
// ---------------------------------------------------------------------
void QuidditchScene::drawRingCorridor(SceneRenderer& renderer) const
{
	const int standSegs = 40;
	const float ca = 74.40f, cb = 46.40f;

	Material matArch(glm::vec3(0.76f, 0.75f, 0.73f), 0.93f, 0.0f, texStone, glm::vec2(1.8f, 2.0f), SURF_STONE);
	Material matDarkWood(glm::vec3(0.42f, 0.32f, 0.24f), 0.84f, 0.0f, texWood, glm::vec2(1.5f, 1.0f), SURF_WOOD);

	auto isCorridorArchBay = [](int idx) -> bool {
		return (idx == 3 || idx == 7 || idx == 13 || idx == 17 ||
				idx == 23 || idx == 27 || idx == 33 || idx == 37);
	};

	for (int i = 0; i < standSegs; i++) {
		if (i == 0 || i == standSegs - 1 || i == standSegs / 2 - 1 || i == standSegs / 2) continue;

		float a0 = 2.0f * (float)M_PI * i / standSegs;
		float a1 = 2.0f * (float)M_PI * (i + 1) / standSegs;
		glm::vec3 c0(ca * cosf(a0), 0.0f, cb * sinf(a0));
		glm::vec3 c1(ca * cosf(a1), 0.0f, cb * sinf(a1));
		glm::vec3 cMid = (c0 + c1) * 0.5f;
		glm::vec3 tang = glm::normalize(c1 - c0);
		glm::vec3 inward = glm::normalize(glm::cross(tang, glm::vec3(0.0f, 1.0f, 0.0f)));
		float faceYaw = atan2f(inward.x, inward.z);
		float tangYaw = atan2f(tang.x, tang.z);

		glm::mat4 cm(1.0f);
		cm = glm::translate(cm, cMid);
		cm = glm::rotate(cm, faceYaw, glm::vec3(0.0f, 1.0f, 0.0f));

		// 1) 露天横跨深沟粗橡木顶梁（移除斜撑木棍与侧木桥，净收于内外墙之间，绝不穿出外侧墙体）
		if (i % 2 == 0) {
			glm::mat4 mBeam = glm::translate(cm, glm::vec3(0.0f, 2.35f, 0.0f));
			mBeam = glm::scale(mBeam, glm::vec3(0.38f, 0.38f, 5.70f));
			renderer.draw(meshCube, mBeam, matDarkWood, true);

			glm::mat4 mCorbel = glm::translate(cm, glm::vec3(0.0f, 2.08f, 2.35f));
			mCorbel = glm::scale(mCorbel, glm::vec3(0.38f, 0.36f, 0.72f));
			renderer.draw(meshCube, mCorbel, matDarkWood, true);

			glm::mat4 mTorchWall = glm::translate(cm, glm::vec3(0.0f, -2.35f, -2.48f));
			drawMedievalTorch(renderer, mTorchWall, 0.88f, true, 0.0f);
		}

		// 2) 落地于深沟底部 (-6.50m) 的 8 座纵深石拱门洞（可从拱洞内穿行）
		if (isCorridorArchBay(i)) {
			glm::mat4 mCorrArch(1.0f);
			mCorrArch = glm::translate(mCorrArch, glm::vec3(cMid.x, TRENCH_Y, cMid.z));
			mCorrArch = glm::rotate(mCorrArch, tangYaw, glm::vec3(0.0f, 1.0f, 0.0f));
			renderer.draw(meshCorridorArch, mCorrArch, matArch, true);
		}

		// 3) 廊道外侧深橡木壁上高悬的四学院垂幔
		if (i % 2 == 1) {
			int hIdx = (i / 2) % 4;
			Material matCorrCloth(glm::vec3(0.95f, 0.94f, 0.92f), 0.84f, 0.0f,
								  texHouseTile[hIdx], glm::vec2(0.5f, 0.5f), SURF_CLOTH);
			glm::mat4 mBar = glm::translate(cm, glm::vec3(0.0f, 1.85f, -2.36f));
			mBar = glm::scale(mBar, glm::vec3(2.05f, 0.10f, 0.12f));
			renderer.draw(meshCube, mBar, matDarkWood, false);

			glm::mat4 mFlag = glm::translate(cm, glm::vec3(0.0f, 0.50f, -2.40f));
			mFlag = glm::scale(mFlag, glm::vec3(1.75f, 2.60f, 0.08f));
			renderer.draw(meshCube, mFlag, matCorrCloth, false);
		}
	}
}

// ---------------------------------------------------------------------
// 3. 6 个古铜金得分圆环门柱（金属高反光 PBR 材质 + 雕饰底座与颈环）
// ---------------------------------------------------------------------
void QuidditchScene::drawGoalHoops(SceneRenderer& renderer) const
{
	Material matBronze(glm::vec3(0.86f, 0.66f, 0.24f), 0.26f, 0.90f, texGold, glm::vec2(1.0f, 4.0f));
	Material matBaseStone(glm::vec3(0.74f, 0.72f, 0.72f), 0.85f, 0.0f, texStone, glm::vec2(1.0f), SURF_STONE);

	const float zPos[3]   = { -11.0f, 0.0f, 11.0f };
	const float height[3] = {  12.5f, 18.5f, 14.8f };
	const float hoopR     = 3.55f;

	for (int side = -1; side <= 1; side += 2) {
		float x = side * 58.0f;
		for (int i = 0; i < 3; i++) {
			float h = height[i];
			// 石砌阶梯柱座
			glm::mat4 mPed = glm::translate(glm::mat4(1.0f), glm::vec3(x, 0.36f, zPos[i]));
			mPed = glm::scale(mPed, glm::vec3(0.95f, 0.72f, 0.95f));
			renderer.draw(meshCylinder, mPed, matBaseStone, true);

			// 古铜金装饰基环
			glm::mat4 mCollar0 = glm::translate(glm::mat4(1.0f), glm::vec3(x, 0.86f, zPos[i]));
			mCollar0 = glm::scale(mCollar0, glm::vec3(0.56f, 0.36f, 0.56f));
			renderer.draw(meshCylinder, mCollar0, matBronze, true);

			// 细长古铜金立柱
			glm::mat4 mPost = glm::translate(glm::mat4(1.0f), glm::vec3(x, h * 0.5f, zPos[i]));
			mPost = glm::scale(mPost, glm::vec3(0.20f, h, 0.20f));
			renderer.draw(meshCylinder, mPost, matBronze, true);

			// 柱顶环托
			glm::mat4 mNeck = glm::translate(glm::mat4(1.0f), glm::vec3(x, h - 0.16f, zPos[i]));
			mNeck = glm::scale(mNeck, glm::vec3(0.42f, 0.46f, 0.42f));
			renderer.draw(meshCylinder, mNeck, matBronze, true);

			// 高反光金属圆环
			glm::mat4 mHoop = glm::translate(glm::mat4(1.0f), glm::vec3(x, h + hoopR, zPos[i]));
			mHoop = glm::rotate(mHoop, (float)M_PI * 0.5f, glm::vec3(0.0f, 1.0f, 0.0f));
			mHoop = glm::scale(mHoop, glm::vec3(hoopR, hoopR, hoopR));
			renderer.draw(meshTorus, mHoop, matBronze, true);
		}
	}
}

// ---------------------------------------------------------------------
// 4. 参照《场景素材.mp4》前半段构建：简洁大气的环绕木构挂毯看台
//    + 16 座高耸入云的四学院挂毯观赛高塔（35m~46m，贴满四学院棋盘格挂毯与完整院徽！）
//    + 北侧中央解说席主塔
// ---------------------------------------------------------------------
void QuidditchScene::drawGrandstandsAndTowers(SceneRenderer& renderer) const
{
	Material matStone(glm::vec3(0.76f, 0.75f, 0.73f), 0.93f, 0.0f, texStone, glm::vec2(2.0f, 2.0f), SURF_STONE);
	Material matTimber(glm::vec3(0.74f, 0.64f, 0.54f), 0.80f, 0.0f, texWood, glm::vec2(2.0f, 1.0f), SURF_WOOD);
	Material matDarkWood(glm::vec3(0.46f, 0.36f, 0.28f), 0.84f, 0.0f, texWood, glm::vec2(1.5f, 1.2f), SURF_WOOD);
	Material matSlate(glm::vec3(0.68f, 0.72f, 0.78f), 0.62f, 0.08f, texSlate, glm::vec2(2.0f, 2.0f));
	Material matFinial(glm::vec3(0.86f, 0.68f, 0.25f), 0.28f, 0.88f);
	Material matIron(glm::vec3(0.16f, 0.16f, 0.18f), 0.42f, 0.82f);

	// ---------- 4A. 参照《场景素材2.mp4》重构：高架木构阶梯大看台 + 外围采用《木质看台纹理》贴图 ----------
	const int standSegs = 40;
	const float saIn = 77.2f, sbIn = 49.2f;
	for (int i = 0; i < standSegs; i++) {
		bool isMainGateBay = (i == 0 || i == standSegs - 1 || i == standSegs / 2 - 1 || i == standSegs / 2);
		float a0 = 2.0f * (float)M_PI * i / standSegs;
		float a1 = 2.0f * (float)M_PI * (i + 1) / standSegs;
		glm::vec3 q0(saIn * cosf(a0), 0.0f, sbIn * sinf(a0));
		glm::vec3 q1(saIn * cosf(a1), 0.0f, sbIn * sinf(a1));
		glm::vec3 qMid = (q0 + q1) * 0.5f;
		glm::vec3 tang = glm::normalize(q1 - q0);
		glm::vec3 inward = glm::normalize(glm::cross(tang, glm::vec3(0.0f, 1.0f, 0.0f)));
		float panelLen = glm::length(q1 - q0);
		float faceYaw  = atan2f(inward.x, inward.z);

		glm::mat4 st(1.0f);
		st = glm::translate(st, qMid);
		st = glm::rotate(st, faceYaw, glm::vec3(0.0f, 1.0f, 0.0f));

		if (isMainGateBay) {
			// 东西主拱门桥底延续石砌挡土封闭墙（y ∈ [-6.68, -0.18]），彻底封死深沟地下出口，消除穿入地底空洞！
			Material matGateSeal(glm::vec3(0.76f, 0.75f, 0.73f), 0.93f, 0.0f, texStone,
								 glm::vec2(glm::max(1.0f, roundf(panelLen / 2.6f)), 2.0f), SURF_STONE);
			glm::mat4 mSeal = glm::translate(st, glm::vec3(0.0f, -3.43f, -0.30f));
			mSeal = glm::scale(mSeal, glm::vec3(panelLen + 0.35f, 6.50f, 0.90f));
			renderer.draw(meshCube, mSeal, matGateSeal, true);
			continue;
		}

		// 1) 下沉环形廊道外侧看台基底护墙（采用《木质看台纹理》保持内外看台结构木色统一）
		Material matPlinth(glm::vec3(0.76f, 0.75f, 0.73f), 0.93f, 0.0f, texStone,
						   glm::vec2(glm::max(1.0f, roundf(panelLen / 2.6f)), 0.50f), SURF_STONE);
		glm::mat4 mPlinth = glm::translate(st, glm::vec3(0.0f, -6.25f, -0.05f));
		mPlinth = glm::scale(mPlinth, glm::vec3(panelLen + 0.25f, 0.80f, 0.62f));
		renderer.draw(meshCube, mPlinth, matPlinth, true);

		float extRepeatU = glm::max(1.0f, roundf(panelLen / 4.0f));
		Material matStandExtLower(glm::vec3(0.94f, 0.91f, 0.88f), 0.82f, 0.0f, texStandWoodExt,
								  glm::vec2(extRepeatU, 2.4f), SURF_WOOD);
		glm::mat4 mLowerWall = glm::translate(st, glm::vec3(0.0f, -1.00f, -0.24f));
		mLowerWall = glm::scale(mLowerWall, glm::vec3(panelLen + 0.22f, 9.70f, 0.52f));
		renderer.draw(meshCube, mLowerWall, matStandExtLower, true);

		for (int col = -1; col <= 1; col++) {
			float cx = col * (panelLen * 0.5f);
			glm::mat4 mCol = glm::translate(st, glm::vec3(cx, -1.40f, -0.04f));
			mCol = glm::scale(mCol, glm::vec3((col == 0) ? 0.36f : 0.44f, 10.50f, (col == 0) ? 0.44f : 0.50f));
			renderer.draw(meshCube, mCol, matDarkWood, true);
		}

		// 2) 中层面向球场的四学院挂毯护墙（y ∈ [3.85, 6.45]，高出前方 +3.72m 石围墙压顶）
		int standHouse = (i / 2) % 4;
		float clothW = glm::max(1.0f, panelLen - 0.34f);
		float uCols  = (clothW < 8.8f) ? 0.75f : 1.0f;
		Material matStandCloth(glm::vec3(0.95f, 0.94f, 0.92f), 0.84f, 0.0f,
							   texHouseTile[standHouse], glm::vec2(uCols, 0.25f), SURF_CLOTH);
		glm::mat4 mDrape = glm::translate(st, glm::vec3(0.0f, 5.15f, -0.04f));
		mDrape = glm::scale(mDrape, glm::vec3(clothW, 2.60f, 0.16f));
		renderer.draw(meshCube, mDrape, matStandCloth, false);

		glm::mat4 mSill = glm::translate(st, glm::vec3(0.0f, 3.84f, 0.02f));
		mSill = glm::scale(mSill, glm::vec3(panelLen + 0.12f, 0.22f, 0.34f));
		renderer.draw(meshCube, mSill, matDarkWood, false);

		glm::mat4 mRail = glm::translate(st, glm::vec3(0.0f, 6.52f, 0.02f));
		mRail = glm::scale(mRail, glm::vec3(panelLen + 0.12f, 0.26f, 0.36f));
		renderer.draw(meshCube, mRail, matDarkWood, false);

		for (int endSide = 0; endSide < 2; endSide++) {
			glm::vec3 jp = (endSide == 0) ? q0 : q1;
			glm::mat4 mPost = glm::translate(glm::mat4(1.0f), jp + glm::vec3(0.0f, 5.18f, 0.0f));
			mPost = glm::rotate(mPost, faceYaw, glm::vec3(0.0f, 1.0f, 0.0f));
			mPost = glm::scale(mPost, glm::vec3(0.38f, 2.74f, 0.38f));
			renderer.draw(meshCube, mPost, matDarkWood, false);
		}

		// 3) 上层 7 级陡峭立体木质坐席阶梯（按梯级半径线性放大宽度，严密咬合无竖向裂缝）
		glm::vec3 q0Out((saIn + 8.22f) * cosf(a0), 0.0f, (sbIn + 8.22f) * sinf(a0));
		glm::vec3 q1Out((saIn + 8.22f) * cosf(a1), 0.0f, (sbIn + 8.22f) * sinf(a1));
		float outerLen = glm::length(q1Out - q0Out) + 1.05f;

		for (int tier = 0; tier < 7; tier++) {
			float ty = 4.45f + tier * 1.06f;
			float tz = -0.88f - tier * 1.12f;
			float tierLen = glm::mix(panelLen + 0.45f, outerLen, (tier + 1.0f) / 7.2f);
			glm::mat4 mStep = glm::translate(st, glm::vec3(0.0f, ty, tz));
			mStep = glm::scale(mStep, glm::vec3(tierLen, 0.26f, 1.18f));
			renderer.draw(meshCube, mStep, matTimber, true);

			glm::mat4 mRiser = glm::translate(st, glm::vec3(0.0f, ty - 0.50f, tz + 0.48f));
			mRiser = glm::scale(mRiser, glm::vec3(tierLen, 0.92f, 0.22f));
			renderer.draw(meshCube, mRiser, matDarkWood, true);

			if (i % 2 == 1) {
				glm::mat4 mAisle = glm::translate(st, glm::vec3(0.0f, ty + 0.15f, tz + 0.18f));
				mAisle = glm::scale(mAisle, glm::vec3(1.42f, 0.14f, 0.58f));
				renderer.draw(meshCube, mAisle, matDarkWood, false);
			}
		}

		// 4) 后部看台外围无缝实体木板背墙（外环宽度精准延展至 outerLen，并封闭拱门邻接侧山墙，彻底修补多处外墙缺漏）
		Material matStandExtBack(glm::vec3(0.96f, 0.93f, 0.90f), 0.80f, 0.0f, texStandWoodExt,
								 glm::vec2(glm::max(1.0f, roundf(outerLen / 4.0f)), 2.8f), SURF_WOOD);
		glm::mat4 mBack = glm::translate(st, glm::vec3(0.0f, 5.70f, -8.22f));
		mBack = glm::scale(mBack, glm::vec3(outerLen, 11.80f, 0.48f));
		renderer.draw(meshCube, mBack, matStandExtBack, true);

		if (i == 1 || i == 21 || i == 18 || i == 38) {
			float cheekSide = (i == 1 || i == 21) ? -1.0f : 1.0f;
			glm::mat4 mCheek = glm::translate(st, glm::vec3(cheekSide * (outerLen * 0.47f), 5.65f, -4.11f));
			mCheek = glm::scale(mCheek, glm::vec3(0.45f, 11.70f, 8.60f));
			renderer.draw(meshCube, mCheek, matStandExtBack, true);
		}

		// 看台外侧面结构立柱、拼接角柱与腰线压条
		for (int ep = -1; ep <= 1; ep += 2) {
			glm::mat4 mExtPost = glm::translate(st, glm::vec3(ep * (outerLen * 0.46f), 5.80f, -8.46f));
			mExtPost = glm::scale(mExtPost, glm::vec3(0.46f, 11.90f, 0.36f));
			renderer.draw(meshCube, mExtPost, matDarkWood, true);
		}
		glm::mat4 mExtLedger = glm::translate(st, glm::vec3(0.0f, 5.95f, -8.48f));
		mExtLedger = glm::scale(mExtLedger, glm::vec3(outerLen, 0.34f, 0.28f));
		renderer.draw(meshCube, mExtLedger, matDarkWood, false);

		glm::mat4 mTopRail = glm::translate(st, glm::vec3(0.0f, 12.92f, -8.22f));
		mTopRail = glm::scale(mTopRail, glm::vec3(outerLen, 0.20f, 0.24f));
		renderer.draw(meshCube, mTopRail, matDarkWood, true);

		glm::mat4 mMidRail = glm::translate(st, glm::vec3(0.0f, 12.30f, -8.22f));
		mMidRail = glm::scale(mMidRail, glm::vec3(outerLen, 0.14f, 0.18f));
		renderer.draw(meshCube, mMidRail, matDarkWood, false);

		for (int b = -1; b <= 1; b++) {
			glm::mat4 mBal = glm::translate(st, glm::vec3(b * (outerLen * 0.42f), 12.30f, -8.22f));
			mBal = glm::scale(mBal, glm::vec3(0.24f, 1.38f, 0.26f));
			renderer.draw(meshCube, mBal, matDarkWood, false);
		}
	}

	// ---------- 4B. 16 座对照《高塔素材.jpg》重塑的四学院观赛高塔 ----------
	//     保留原 2048px 四学院无缝棋盘格挂毯与 4 面随风轻拂主旗，形态完全贴合素材：
	//     看台前斜坡阶梯入口 + 修长挂毯塔身 + 标志性无前柱 C 型斜开口观赛亭 + 檐口波浪花边裙 + 条纹尖塔顶
	const int numTowers = 16;
	const float ta = 84.8f, tb = 56.6f;
	for (int i = 0; i < numTowers; i++) {
		int house = i % 4;
		float ang = 2.0f * (float)M_PI * i / numTowers + 0.196f;
		float x = ta * cosf(ang), z = tb * sinf(ang);
		float faceYaw = atan2f(-x, -z);

		bool isTall = (i == 1 || i == 3 || i == 4 || i == 6 || i == 9 || i == 11 || i == 12 || i == 14);
		bool hasHeroFlag = (i == 3 || i == 6 || i == 9 || i == 12);

		float baseH  = 7.2f;
		float towerW = 7.4f;
		float towerD = 7.0f;
		float tileRepeatY = isTall ? 4.0f : 3.0f;
		float shaftH = isTall ? 26.0f : 19.5f;

		Material matTowerRoof(glm::vec3(0.95f, 0.94f, 0.92f), 0.88f, 0.0f,
							  texHouseRoof[house], glm::vec2(1.0f, 1.0f), SURF_CLOTH);
		Material matValanceCloth(glm::vec3(0.84f, 0.82f, 0.80f), 0.90f, 0.0f,
								 texHouseRoof[house], glm::vec2(1.0f, 1.0f), SURF_CLOTH);
		Material matTowerTile(glm::vec3(0.96f, 0.95f, 0.94f), 0.84f, 0.0f,
							  texHouseTile[house], glm::vec2(1.0f, tileRepeatY), SURF_CLOTH);
		Material matBaseExtWood(glm::vec3(0.92f, 0.89f, 0.86f), 0.82f, 0.0f,
								texStandWoodExt, glm::vec2(2.0f, 2.0f), SURF_WOOD);

		MatrixStack ms;
		glm::mat4 model(1.0f);

		// L0 + L1：外围木构塔基 + 看台前方斜坡通道入口厢（稳居看台前栏后方且抬升防与下方看台互相穿插）
		model = glm::translate(model, glm::vec3(x, 0.0f, z));
		model = glm::rotate(model, faceYaw, glm::vec3(0.0f, 1.0f, 0.0f));
		{
			glm::mat4 mBase = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, baseH * 0.5f, 0.0f));
			mBase = glm::scale(mBase, glm::vec3(towerW + 0.36f, baseH, towerD + 0.36f));
			renderer.draw(meshCube, model * mBase, matBaseExtWood, true);

			for (int cx = -1; cx <= 1; cx += 2) {
				for (int cz = -1; cz <= 1; cz += 2) {
					glm::mat4 mLeg = glm::translate(glm::mat4(1.0f), glm::vec3(cx * (towerW * 0.52f), baseH * 0.5f, cz * (towerD * 0.52f)));
					mLeg = glm::scale(mLeg, glm::vec3(0.56f, baseH + 0.4f, 0.56f));
					renderer.draw(meshCube, model * mLeg, matDarkWood, true);
				}
			}

			// 看台前方斜坡梯道壁（深 2.55m 止步于前看台栏杆之后，彻底消除栏杆/阶梯穿模）
			Material matChuteTile(glm::vec3(0.96f, 0.95f, 0.94f), 0.84f, 0.0f,
								  texHouseTile[house], glm::vec2(1.0f, 1.0f), SURF_CLOTH);
			glm::mat4 mChuteSub = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 3.10f, towerD * 0.5f + 1.24f));
			mChuteSub = glm::scale(mChuteSub, glm::vec3(4.20f, 6.20f, 2.48f));
			renderer.draw(meshCube, model * mChuteSub, matBaseExtWood, true);

			glm::mat4 mChute = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 6.00f, towerD * 0.5f));
			mChute = glm::scale(mChute, glm::vec3(4.25f, 5.60f, 2.55f));
			renderer.draw(meshTowerStairChute, model * mChute, matChuteTile, true);

			for (int step = 0; step < 5; step++) {
				float su = (step + 0.5f) / 5.0f;
				glm::mat4 mSt = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 6.95f + (1.0f - su) * 2.40f, towerD * 0.5f + su * 2.32f));
				mSt = glm::scale(mSt, glm::vec3(3.45f, 0.36f, 0.56f));
				renderer.draw(meshCube, model * mSt, matDarkWood, false);
			}
			float chuteSlope = atan2f(5.60f * 0.48f, 2.55f);
			for (int sx = -1; sx <= 1; sx += 2) {
				glm::mat4 mRail = glm::translate(glm::mat4(1.0f), glm::vec3(sx * 1.96f, 6.00f + 5.60f * 0.76f, towerD * 0.5f + 1.28f));
				mRail = glm::rotate(mRail, chuteSlope, glm::vec3(1.0f, 0.0f, 0.0f));
				mRail = glm::scale(mRail, glm::vec3(0.32f, 0.24f, 3.85f));
				renderer.draw(meshCube, model * mRail, matDarkWood, false);
			}

			Material matDoorDark(glm::vec3(0.08f, 0.07f, 0.07f), 0.92f, 0.0f);
			glm::mat4 mDoor = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 10.35f, towerD * 0.5f + 0.06f));
			mDoor = glm::scale(mDoor, glm::vec3(2.4f, 3.2f, 0.20f));
			renderer.draw(meshCube, model * mDoor, matDoorDark, false);
		}

		// L2：修长四学院无缝挂毯塔身 + 四角纤细深橡木垂直收边柱
		model = glm::translate(model, glm::vec3(0.0f, baseH, 0.0f));
		ms.push(model);
		{
			glm::mat4 mShaft = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, shaftH * 0.5f, 0.0f));
			mShaft = glm::scale(mShaft, glm::vec3(towerW, shaftH, towerD));
			renderer.draw(meshCube, model * mShaft, matTowerTile, true);

			for (int cx = -1; cx <= 1; cx += 2) {
				for (int cz = -1; cz <= 1; cz += 2) {
					glm::mat4 mTrim = glm::translate(glm::mat4(1.0f), glm::vec3(cx * (towerW * 0.505f), shaftH * 0.5f, cz * (towerD * 0.505f)));
					mTrim = glm::scale(mTrim, glm::vec3(0.28f, shaftH + 0.15f, 0.28f));
					renderer.draw(meshCube, model * mTrim, matDarkWood, false);
				}
			}

			glm::mat4 mNeckTrim = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, shaftH - 0.12f, 0.0f));
			mNeckTrim = glm::scale(mNeckTrim, glm::vec3(towerW + 0.34f, 0.24f, towerD + 0.34f));
			renderer.draw(meshCube, model * mNeckTrim, matDarkWood, false);
		}

		// L3 + L4：加宽直顶 C 型大开口观赛亭 + 5 级木座椅栏 + 梯子/木骨架/学院盾徽 + 波浪花边尖塔顶
		model = glm::translate(model, glm::vec3(0.0f, shaftH, 0.0f));
		{
			float upperH = isTall ? 10.6f : 9.4f;
			float boxW   = towerW + 0.36f;
			float boxD   = towerD + 0.46f;
			float fwdOff = 0.18f;

			Material matOpenMouthTile(glm::vec3(0.96f, 0.95f, 0.94f), 0.84f, 0.0f,
									  texHouseTile[house], glm::vec2(1.0f, 1.5f), SURF_CLOTH);

			glm::mat4 mOpenBox = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, fwdOff));
			mOpenBox = glm::scale(mOpenBox, glm::vec3(boxW, upperH, boxD));
			renderer.draw(meshTowerOpenMouth, model * mOpenBox, matOpenMouthTile, true);

			// 开口左右下斜边护墙顶压深橡木扶手（从前低 lip 0.06 斜升至后脊 0.34）
			float mouthSlope = atan2f(upperH * (0.34f - 0.06f), boxD * 0.72f);
			for (int sx = -1; sx <= 1; sx += 2) {
				glm::mat4 mSideCop = glm::translate(glm::mat4(1.0f),
													glm::vec3(sx * (boxW * 0.46f), upperH * 0.20f, fwdOff + boxD * 0.14f));
				mSideCop = glm::rotate(mSideCop, mouthSlope, glm::vec3(1.0f, 0.0f, 0.0f));
				mSideCop = glm::scale(mSideCop, glm::vec3(0.30f, 0.22f, boxD * 0.74f));
				renderer.draw(meshCube, model * mSideCop, matDarkWood, false);
			}

			// 内部 5 排阶梯木座椅栏（严格贴合下斜坡高度并收入左右护墙之内）
			float benchW = boxW * 0.80f;
			for (int row = 0; row < 5; row++) {
				float rowZNorm = 0.39f - row * 0.125f;
				float rowYNorm = 0.08f + row * 0.062f;
				float rz = fwdOff + boxD * rowZNorm;
				float ry = upperH * rowYNorm;

				glm::mat4 mSeat = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, ry, rz));
				mSeat = glm::scale(mSeat, glm::vec3(benchW, 0.20f, boxD * 0.12f));
				renderer.draw(meshCube, model * mSeat, matTimber, false);

				glm::mat4 mRiser = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, ry - upperH * 0.032f, rz + boxD * 0.052f));
				mRiser = glm::scale(mRiser, glm::vec3(benchW, upperH * 0.064f, 0.14f));
				renderer.draw(meshCube, model * mRiser, matDarkWood, false);
			}

			// 座椅正中纵贯斜撑主梁 + 后壁半高深橡木护墙板与纵横构架
			glm::mat4 mStringer = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, upperH * 0.17f, fwdOff + boxD * 0.14f));
			mStringer = glm::rotate(mStringer, mouthSlope, glm::vec3(1.0f, 0.0f, 0.0f));
			mStringer = glm::scale(mStringer, glm::vec3(0.28f, 0.28f, boxD * 0.68f));
			renderer.draw(meshCube, model * mStringer, matDarkWood, false);

			float backInnerZ = fwdOff - boxD * 0.205f;
			glm::mat4 mWainscot = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, upperH * 0.405f, backInnerZ));
			mWainscot = glm::scale(mWainscot, glm::vec3(boxW * 0.82f, upperH * 0.15f, 0.12f));
			renderer.draw(meshCube, model * mWainscot, matDarkWood, false);

			glm::mat4 mMidPost = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, upperH * 0.64f, backInnerZ));
			mMidPost = glm::scale(mMidPost, glm::vec3(0.24f, upperH * 0.62f, 0.18f));
			renderer.draw(meshCube, model * mMidPost, matDarkWood, false);

			for (int sx = -1; sx <= 1; sx += 2) {
				glm::mat4 mSidePost = glm::translate(glm::mat4(1.0f), glm::vec3(sx * (boxW * 0.415f), upperH * 0.64f, backInnerZ + 0.06f));
				mSidePost = glm::scale(mSidePost, glm::vec3(0.26f, upperH * 0.62f, 0.26f));
				renderer.draw(meshCube, model * mSidePost, matDarkWood, false);

				// 贴合左右侧檐边的小木斜撑（对照图 2 顶檐侧支撑，绝不遮挡正面视野）
				glm::mat4 mCornerStrut = glm::translate(glm::mat4(1.0f), glm::vec3(sx * (boxW * 0.435f), upperH * 0.78f, fwdOff + boxD * 0.13f));
				mCornerStrut = glm::rotate(mCornerStrut, glm::radians(-34.0f), glm::vec3(1.0f, 0.0f, 0.0f));
				mCornerStrut = glm::scale(mCornerStrut, glm::vec3(0.20f, 0.22f, boxD * 0.72f));
				renderer.draw(meshCube, model * mCornerStrut, matDarkWood, false);
			}

			// 顶排右侧小木梯（呼应参考图 2 座椅顶排立梯细节）
			float ladX = boxW * 0.22f;
			float ladZ = fwdOff - boxD * 0.145f;
			for (int ls = -1; ls <= 1; ls += 2) {
				glm::mat4 mLadRail = glm::translate(glm::mat4(1.0f), glm::vec3(ladX + ls * 0.36f, upperH * 0.45f, ladZ));
				mLadRail = glm::rotate(mLadRail, glm::radians(-12.0f), glm::vec3(1.0f, 0.0f, 0.0f));
				mLadRail = glm::scale(mLadRail, glm::vec3(0.08f, upperH * 0.24f, 0.09f));
				renderer.draw(meshCube, model * mLadRail, matTimber, false);
			}
			for (int lr = 0; lr < 5; lr++) {
				float ry = upperH * (0.355f + lr * 0.044f);
				float rz = ladZ - lr * 0.09f;
				glm::mat4 mRung = glm::translate(glm::mat4(1.0f), glm::vec3(ladX, ry, rz));
				mRung = glm::scale(mRung, glm::vec3(0.76f, 0.06f, 0.06f));
				renderer.draw(meshCube, model * mRung, matTimber, false);
			}

			// 后壁高悬带木框学院纹章盾牌
			Material matShieldCrest(glm::vec3(0.95f, 0.94f, 0.92f), 0.78f, 0.0f,
									texHouseCrest[house], glm::vec2(1.0f, 1.0f), SURF_CLOTH);
			glm::mat4 mShieldFrame = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, upperH * 0.72f, backInnerZ + 0.08f));
			mShieldFrame = glm::scale(mShieldFrame, glm::vec3(2.45f, 1.65f, 0.14f));
			renderer.draw(meshCube, model * mShieldFrame, matDarkWood, false);

			glm::mat4 mShield = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, upperH * 0.72f, backInnerZ + 0.14f));
			mShield = glm::scale(mShield, glm::vec3(2.20f, 1.44f, 0.08f));
			renderer.draw(meshCube, model * mShield, matShieldCrest, false);

			// 顶檐挑板 + 精准贴合四方屋檐的波浪花边裙 + 四面收腰画布尖顶（彻底消除正方体顶角外露）
			float canopyZ = fwdOff + boxD * 0.03f;
			float eaveW   = boxW + 0.52f;
			float eaveD   = boxD * 1.06f + 0.52f;

			glm::mat4 mEaveTrim = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, upperH - 0.04f, canopyZ));
			mEaveTrim = glm::scale(mEaveTrim, glm::vec3(eaveW, 0.26f, eaveD));
			renderer.draw(meshCube, model * mEaveTrim, matDarkWood, false);

			glm::mat4 mValance = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, upperH - 0.04f, canopyZ));
			mValance = glm::scale(mValance, glm::vec3(eaveW + 0.06f, 2.25f, eaveD + 0.06f));
			renderer.draw(meshTowerValance, model * mValance, matValanceCloth, false);

			// 全部 16 座学院高塔统一使用四面收腰帐篷顶，底檐外挑完全包裹下方木檐四角
			float roofH = isTall ? 10.0f : 8.5f;
			float roofHalfX = (eaveW * 0.5f + 0.24f) / 1.12f;
			float roofHalfZ = (eaveD * 0.5f + 0.24f) / 1.12f;
			glm::mat4 mRoof = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, upperH + 0.02f, canopyZ));
			glm::mat4 mQuad = glm::scale(mRoof, glm::vec3(roofHalfX, roofH, roofHalfZ));
			renderer.draw(meshSpireQuad, model * mQuad, matTowerRoof, true);

			// 塔尖古金顶饰柱、金球与飘动旗帜
			float poleBase = upperH + roofH;
			float poleZ    = canopyZ;
			float poleH    = hasHeroFlag ? 9.2f : 5.6f;

			glm::mat4 mCollar = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, poleBase + 0.14f, poleZ));
			mCollar = glm::scale(mCollar, glm::vec3(0.30f, 0.42f, 0.30f));
			renderer.draw(meshCylinder, model * mCollar, matFinial, false);

			glm::mat4 mPole = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, poleBase + poleH * 0.48f, poleZ));
			mPole = glm::scale(mPole, glm::vec3(0.11f, poleH, 0.11f));
			renderer.draw(meshCylinder, model * mPole, matFinial, true);

			glm::mat4 mKnob = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, poleBase + poleH - 0.15f, poleZ));
			mKnob = glm::scale(mKnob, glm::vec3(0.24f));
			renderer.draw(meshSphere, model * mKnob, matFinial, false);

			if (renderer.isBakingStatic()) {
				CachedFlagAnchor fa;
				fa.towerModel = model;
				fa.poleY      = poleBase + poleH;
				fa.poleZ      = poleZ;
				fa.house      = house;
				fa.towerIdx   = i;
				fa.isHero     = hasHeroFlag;
				cachedTowerFlags.push_back(fa);
			}
			else if (hasHeroFlag) {
				Material matHeroFlag(glm::vec3(0.98f, 0.97f, 0.95f), 0.78f, 0.0f,
									 texHouseCrest[house], glm::vec2(1.0f, 1.0f), SURF_CLOTH);
				matHeroFlag.isFlag = true;
				float gentleYaw = glm::radians(6.5f * sinf(elapsedTime * 1.15f + i * 1.1f));
				glm::mat4 mFlagRoot = glm::translate(model, glm::vec3(0.0f, poleBase + poleH - 3.05f, poleZ));
				mFlagRoot = glm::rotate(mFlagRoot, gentleYaw, glm::vec3(0.0f, 1.0f, 0.0f));
				mFlagRoot = glm::scale(mFlagRoot, glm::vec3(8.4f, 5.6f, 8.4f));
				renderer.draw(meshHouseFlag, mFlagRoot, matHeroFlag, false);
			}
			else {
				// 其余 12 座塔顶悬挂轻巧织物学院尖旗（呼应高塔素材塔尖旗帜轮廓）
				Material matTipFlag(HOUSE_PRIMARY[house], 0.80f, 0.0f, texPennant, glm::vec2(1.0f, 1.0f), SURF_CLOTH);
				matTipFlag.windMode = 3;
				glm::mat4 mTipF = glm::translate(model, glm::vec3(0.0f, poleBase + poleH - 0.45f, poleZ));
				mTipF = glm::rotate(mTipF, (float)M_PI * 0.5f + glm::radians(8.0f * sinf(elapsedTime * 1.6f + i)), glm::vec3(0.0f, 1.0f, 0.0f));
				mTipF = glm::scale(mTipF, glm::vec3(1.1f, 3.6f, 1.0f));
				renderer.draw(meshPennant, mTipF, matTipFlag, false);
			}
		}
		model = ms.pop();
	}

	// ---------- 4C. 北侧中央《霍格沃茨之遗》教授观礼 / 解说席主阁楼 (0, 0, -58.5) ----------
	{
		glm::mat4 cp = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -58.5f));
		Material matPavStone(glm::vec3(0.76f, 0.75f, 0.73f), 0.93f, 0.0f, texStone, glm::vec2(3.0f, 2.2f), SURF_STONE);
		Material matPavWoodExt(glm::vec3(0.95f, 0.92f, 0.89f), 0.80f, 0.0f, texStandWoodExt, glm::vec2(2.0f, 1.5f), SURF_WOOD);
		Material matPavHouse(HOUSE_PRIMARY[playerHouseIdx], 0.80f, 0.0f, texRobe, glm::vec2(2.0f, 2.0f), SURF_CLOTH);
		Material matPavCloth(glm::vec3(0.96f, 0.95f, 0.94f), 0.84f, 0.0f,
							 texHouseTile[playerHouseIdx], glm::vec2(2.0f, 0.25f), SURF_CLOTH);
		Material matPavBanner(glm::vec3(0.96f, 0.95f, 0.94f), 0.84f, 0.0f,
							  texHouseTile[playerHouseIdx], glm::vec2(0.5f, 1.0f), SURF_CLOTH);

		// 1) 多层阶梯扶壁石座与高出看台顶沿的石砌门廊层（y ∈ [0, 17.5]，高出前方 10.8m 看台）
		glm::mat4 mBaseLow = glm::translate(cp, glm::vec3(0.0f, 5.6f, 0.0f));
		mBaseLow = glm::scale(mBaseLow, glm::vec3(10.6f, 11.2f, 7.6f));
		renderer.draw(meshCube, mBaseLow, matPavStone, true);

		glm::mat4 mBaseHigh = glm::translate(cp, glm::vec3(0.0f, 14.35f, 0.0f));
		mBaseHigh = glm::scale(mBaseHigh, glm::vec3(10.6f, 6.3f, 7.8f));
		renderer.draw(meshCube, mBaseHigh, matPavStone, true);

		// 四角两级石砌阶梯扶壁墩
		for (int cx = -1; cx <= 1; cx += 2) {
			for (int cz = -1; cz <= 1; cz += 2) {
				glm::mat4 mButLo = glm::translate(cp, glm::vec3(cx * 5.25f, 4.4f, cz * 3.85f));
				mButLo = glm::scale(mButLo, glm::vec3(1.55f, 8.8f, 1.55f));
				renderer.draw(meshCube, mButLo, matStone, true);

				glm::mat4 mButHi = glm::translate(cp, glm::vec3(cx * 5.20f, 13.1f, cz * 3.80f));
				mButHi = glm::scale(mButHi, glm::vec3(1.18f, 8.8f, 1.18f));
				renderer.draw(meshCube, mButHi, matStone, true);
			}
		}

		// 看台上方可见的哥特石拱门门廊（y ∈ [11.0, 15.15], z = +3.92）与深橡木门扉 + 双壁挂火把
		glm::mat4 mDoorRecess = glm::translate(cp, glm::vec3(0.0f, 12.8f, 3.86f));
		mDoorRecess = glm::scale(mDoorRecess, glm::vec3(3.4f, 3.4f, 0.35f));
		renderer.draw(meshCube, mDoorRecess, matDarkWood, false);

		glm::mat4 mPortal = glm::translate(cp, glm::vec3(0.0f, 11.0f, 4.10f));
		mPortal = glm::scale(mPortal, glm::vec3(0.92f, 0.92f, 0.85f));
		renderer.draw(meshWallDoorArch, mPortal, matStone, true);

		for (int sx = -1; sx <= 1; sx += 2) {
			glm::mat4 mTor = glm::translate(cp, glm::vec3(sx * 3.45f, 14.3f, 3.94f));
			drawMedievalTorch(renderer, mTor, 0.95f, true, 0.0f);

			glm::mat4 mBan = glm::translate(cp, glm::vec3(sx * 3.65f, 17.0f, 4.02f));
			mBan = glm::scale(mBan, glm::vec3(1.45f, 3.4f, 1.0f));
			renderer.draw(meshBanner, mBan, matPavBanner, false);
		}

		// 石砌托挑腰线檐口（y = 17.5f）
		glm::mat4 mString = glm::translate(cp, glm::vec3(0.0f, 17.52f, 0.15f));
		mString = glm::scale(mString, glm::vec3(11.8f, 0.64f, 8.7f));
		renderer.draw(meshCube, mString, matStone, true);

		// 2) 上层悬挑 3 拱跨开放式哥特木构解说席凉亭（y ∈ [17.7, 26.2]）
		for (int bx = 0; bx < 4; bx++) {
			float xPos = -4.6f + bx * (9.2f / 3.0f);
			for (int fz = -1; fz <= 1; fz += 2) {
				glm::mat4 mCorb = glm::translate(cp, glm::vec3(xPos, 17.15f, 0.15f + fz * 4.05f));
				mCorb = glm::rotate(mCorb, glm::radians(-fz * 34.0f), glm::vec3(1.0f, 0.0f, 0.0f));
				mCorb = glm::scale(mCorb, glm::vec3(0.34f, 1.45f, 0.40f));
				renderer.draw(meshCube, mCorb, matDarkWood, false);
			}
		}

		glm::mat4 mGalDeck = glm::translate(cp, glm::vec3(0.0f, 17.92f, 0.25f));
		mGalDeck = glm::scale(mGalDeck, glm::vec3(12.6f, 0.52f, 9.1f));
		renderer.draw(meshCube, mGalDeck, matDarkWood, true);

		// 侧面与背面木墙（采用《木质看台纹理》）+ 4 根深橡木角柱
		glm::mat4 mBackLoggia = glm::translate(cp, glm::vec3(0.0f, 22.05f, -4.08f));
		mBackLoggia = glm::scale(mBackLoggia, glm::vec3(12.1f, 7.8f, 0.44f));
		renderer.draw(meshCube, mBackLoggia, matPavWoodExt, true);

		for (int sx = -1; sx <= 1; sx += 2) {
			glm::mat4 mSideLoggia = glm::translate(cp, glm::vec3(sx * 5.88f, 22.05f, 0.15f));
			mSideLoggia = glm::scale(mSideLoggia, glm::vec3(0.44f, 7.8f, 8.6f));
			renderer.draw(meshCube, mSideLoggia, matPavWoodExt, true);
		}

		// 面向球场的 3 跨哥特尖拱长廊与精细铅框彩窗
		glm::mat4 mFrontPara = glm::translate(cp, glm::vec3(0.0f, 18.75f, 4.35f));
		mFrontPara = glm::scale(mFrontPara, glm::vec3(11.6f, 1.50f, 0.34f));
		renderer.draw(meshCube, mFrontPara, matPavCloth, false);

		glm::mat4 mFrontRail = glm::translate(cp, glm::vec3(0.0f, 19.56f, 4.35f));
		mFrontRail = glm::scale(mFrontRail, glm::vec3(11.9f, 0.22f, 0.44f));
		renderer.draw(meshCube, mFrontRail, matFinial, false);

		const float pierX[4] = { -5.70f, -1.95f, 1.95f, 5.70f };
		for (int p = 0; p < 4; p++) {
			glm::mat4 mPier = glm::translate(cp, glm::vec3(pierX[p], 22.10f, 4.35f));
			mPier = glm::scale(mPier, glm::vec3(0.46f, 8.20f, 0.48f));
			renderer.draw(meshCube, mPier, matDarkWood, true);
		}

		// 3 组精细哥特斜撑拱冠 + 退后采光铅框格栅窗（温和微烛光，不再是大块平板亮黄矩形）
		Material matLeadedGlass(
			(skyMode == 0) ? glm::vec3(0.14f, 0.18f, 0.25f) : glm::vec3(0.76f, 0.50f, 0.20f),
			0.22f, 0.05f);
		matLeadedGlass.emissive = (skyMode == 0) ? glm::vec3(0.0f)
			: ((skyMode == 1) ? glm::vec3(0.48f, 0.28f, 0.09f) : glm::vec3(0.78f, 0.45f, 0.14f));

		const float bayC[3] = { -3.82f, 0.0f, 3.82f };
		for (int b = 0; b < 3; b++) {
			float bx = bayC[b];
			// 哥特尖拱斜木梁冠
			for (int s = -1; s <= 1; s += 2) {
				glm::mat4 mArchR = glm::translate(cp, glm::vec3(bx + s * 0.72f, 24.85f, 4.35f));
				mArchR = glm::rotate(mArchR, glm::radians(-s * 34.0f), glm::vec3(0.0f, 0.0f, 1.0f));
				mArchR = glm::scale(mArchR, glm::vec3(0.32f, 2.20f, 0.36f));
				renderer.draw(meshCube, mArchR, matDarkWood, false);
			}

			// 内凹深橡木窗框 + 温和铅框玻璃 + 纵横铁艺窗棂格栅
			glm::mat4 mWinFrame = glm::translate(cp, glm::vec3(bx, 22.05f, 3.68f));
			mWinFrame = glm::scale(mWinFrame, glm::vec3(2.45f, 4.15f, 0.26f));
			renderer.draw(meshCube, mWinFrame, matDarkWood, false);

			glm::mat4 mGlass = glm::translate(cp, glm::vec3(bx, 22.05f, 3.75f));
			mGlass = glm::scale(mGlass, glm::vec3(2.10f, 3.80f, 0.14f));
			if (renderer.isBakingStatic()) {
				cachedPavilionGlass.push_back(mGlass);
			}
			else {
				renderer.draw(meshCube, mGlass, matLeadedGlass, false);
			}

			for (int vm = -1; vm <= 1; vm++) {
				glm::mat4 mMulV = glm::translate(cp, glm::vec3(bx + vm * 0.62f, 22.05f, 3.84f));
				mMulV = glm::scale(mMulV, glm::vec3(0.08f, 3.84f, 0.08f));
				renderer.draw(meshCube, mMulV, matIron, false);
			}
			for (int hm = -1; hm <= 1; hm++) {
				glm::mat4 mMulH = glm::translate(cp, glm::vec3(bx, 22.05f + hm * 1.15f, 3.84f));
				mMulH = glm::scale(mMulH, glm::vec3(2.14f, 0.08f, 0.08f));
				renderer.draw(meshCube, mMulH, matIron, false);
			}
		}

		// 中央解说席雕花木讲台
		glm::mat4 mLectern = glm::translate(cp, glm::vec3(0.0f, 19.65f, 3.96f));
		mLectern = glm::scale(mLectern, glm::vec3(1.25f, 1.35f, 0.62f));
		renderer.draw(meshCube, mLectern, matDarkWood, false);

		// 3) 顶部深橡木挑檐 + 陡峭四棱收腰板岩主尖塔 + 前出三角山墙天窗 + 两侧角落小角楼
		glm::mat4 mPavEave = glm::translate(cp, glm::vec3(0.0f, 26.20f, 0.25f));
		mPavEave = glm::scale(mPavEave, glm::vec3(13.8f, 0.56f, 10.2f));
		renderer.draw(meshCube, mPavEave, matDarkWood, true);

		float mainRoofH = 14.2f;
		glm::mat4 mMainRoof = glm::translate(cp, glm::vec3(0.0f, 26.35f, 0.25f));
		mMainRoof = glm::scale(mMainRoof, glm::vec3(5.65f, mainRoofH, 4.25f));
		renderer.draw(meshSpireQuad, mMainRoof, matSlate, true);

		// 面向球场的前出尖山墙门楼与学院徽章圆牌
		glm::mat4 mDormerBox = glm::translate(cp, glm::vec3(0.0f, 27.9f, 4.25f));
		mDormerBox = glm::scale(mDormerBox, glm::vec3(3.6f, 2.8f, 1.8f));
		renderer.draw(meshCube, mDormerBox, matPavHouse, true);

		glm::mat4 mDormerRoof = glm::translate(cp, glm::vec3(0.0f, 29.2f, 4.30f));
		mDormerRoof = glm::scale(mDormerRoof, glm::vec3(2.15f, 4.4f, 1.35f));
		renderer.draw(meshSpireQuad, mDormerRoof, matSlate, true);

		glm::mat4 mCrestMed = glm::translate(cp, glm::vec3(0.0f, 28.0f, 5.20f));
		mCrestMed = glm::rotate(mCrestMed, (float)M_PI * 0.5f, glm::vec3(1.0f, 0.0f, 0.0f));
		mCrestMed = glm::scale(mCrestMed, glm::vec3(0.95f, 0.16f, 0.95f));
		renderer.draw(meshCylinder, mCrestMed, matFinial, false);

		// 主尖塔古金顶饰柱与金球
		float topY = 26.35f + mainRoofH;
		glm::mat4 mMainFinial = glm::translate(cp, glm::vec3(0.0f, topY + 2.2f, 0.25f));
		mMainFinial = glm::scale(mMainFinial, glm::vec3(0.14f, 4.6f, 0.14f));
		renderer.draw(meshCylinder, mMainFinial, matFinial, true);

		glm::mat4 mMainOrb = glm::translate(cp, glm::vec3(0.0f, topY + 4.5f, 0.25f));
		mMainOrb = glm::scale(mMainOrb, glm::vec3(0.34f));
		renderer.draw(meshSphere, mMainOrb, matFinial, false);

		// 两侧前角精致小尖塔（还原中世纪阁楼双耳小角楼）
		for (int sx = -1; sx <= 1; sx += 2) {
			glm::mat4 mTurBase = glm::translate(cp, glm::vec3(sx * 5.60f, 27.6f, 4.15f));
			mTurBase = glm::scale(mTurBase, glm::vec3(1.55f, 2.6f, 1.55f));
			renderer.draw(meshCube, mTurBase, matPavWoodExt, true);

			glm::mat4 mTurRoof = glm::translate(cp, glm::vec3(sx * 5.60f, 28.85f, 4.15f));
			mTurRoof = glm::scale(mTurRoof, glm::vec3(1.12f, 4.1f, 1.12f));
			renderer.draw(meshSpireOct, mTurRoof, matSlate, true);

			glm::mat4 mTurOrb = glm::translate(cp, glm::vec3(sx * 5.60f, 33.1f, 4.15f));
			mTurOrb = glm::scale(mTurOrb, glm::vec3(0.20f));
			renderer.draw(meshSphere, mTurOrb, matFinial, false);
		}
	}

	// ---------- 4D. 相邻学院高塔间悬垂的双层细腻织物三角小彩旗串（配编织金边纹理与微风摆动） ----------
	Material matRope(glm::vec3(0.14f, 0.11f, 0.09f), 0.88f, 0.0f);
	const float buntingLevels[2] = { 16.5f, 26.2f };
	for (int lvl = 0; lvl < 2; lvl++) {
		for (int t = 0; t < numTowers; t++) {
			int tNext = (t + 1) % numTowers;
			float a0 = 2.0f * (float)M_PI * t / numTowers + 0.196f;
			float a1 = 2.0f * (float)M_PI * tNext / numTowers + 0.196f;
			float aMid = 0.5f * (a0 + a1);
			if (tNext == 0) aMid += (float)M_PI;
			// 跳过正东/正西主拱门飞入航线上方，避免遮挡飞行视线
			if (fabsf(sinf(aMid)) < 0.22f) continue;

			float rOff = (lvl == 0) ? 2.8f : 3.2f;
			glm::vec3 pA((ta - rOff) * cosf(a0), buntingLevels[lvl], (tb - rOff) * sinf(a0));
			glm::vec3 pB((ta - rOff) * cosf(a1), buntingLevels[lvl], (tb - rOff) * sinf(a1));
			glm::vec3 chordDir = glm::normalize(pB - pA);
			float spanYaw = atan2f(chordDir.x, chordDir.z) + (float)M_PI * 0.5f;

			const int ropeSegs = 12;
			glm::vec3 prevPt = pA;
			for (int s = 1; s <= ropeSegs; s++) {
				float u = (float)s / ropeSegs;
				float sag = ((lvl == 0) ? 1.55f : 1.90f) * 4.0f * u * (1.0f - u);
				glm::vec3 curPt = glm::mix(pA, pB, u) - glm::vec3(0.0f, sag, 0.0f);
				glm::vec3 segVec = curPt - prevPt;
				float segL = glm::length(segVec);
				if (segL > 0.01f) {
					glm::mat4 mR = alignZDir((prevPt + curPt) * 0.5f, segVec, 0.032f, segL);
					renderer.draw(meshCylinder, mR, matRope, false);
				}
				if (s < ropeSegs) {
					int hCol = (s % 2 == 0) ? (t % 4) : (tNext % 4);
					glm::vec3 pCol = (s % 3 == 0) ? HOUSE_ACCENT[hCol] : HOUSE_PRIMARY[hCol];
					Material matPennant(pCol * 1.12f, 0.82f, 0.0f, texPennant, glm::vec2(1.0f), SURF_CLOTH);
					matPennant.windMode = 3;
					glm::mat4 mPen = glm::translate(glm::mat4(1.0f), curPt);
					mPen = glm::rotate(mPen, spanYaw, glm::vec3(0.0f, 1.0f, 0.0f));
					mPen = glm::scale(mPen, glm::vec3(0.62f, 0.96f, 1.0f));
					renderer.draw(meshPennant, mPen, matPennant, false);
				}
				prevPt = curPt;
			}
		}
	}
}

// ---------------------------------------------------------------------
// 5. 中世纪锻铁火把组件与 8 座场边石柱火把台（替换全部圆球灯与方灯）
// ---------------------------------------------------------------------
void QuidditchScene::drawMedievalTorch(SceneRenderer& renderer, const glm::mat4& baseMat,
									   float scale, bool wallMounted, float colHeight) const
{
	Material matStone(glm::vec3(0.76f, 0.75f, 0.73f), 0.90f, 0.0f, texStone, glm::vec2(1.0f, 2.0f), SURF_STONE);
	Material matDarkWood(glm::vec3(0.38f, 0.28f, 0.20f), 0.84f, 0.0f, texWood, glm::vec2(1.0f, 1.5f), SURF_WOOD);
	Material matIron(glm::vec3(0.16f, 0.16f, 0.18f), 0.42f, 0.82f);

	Material matEmber(glm::vec3(0.24f, 0.08f, 0.03f), 0.88f, 0.0f);
	matEmber.emissive = (skyMode == 0) ? glm::vec3(0.45f, 0.18f, 0.06f)
		: ((skyMode == 1) ? glm::vec3(0.90f, 0.34f, 0.10f) : glm::vec3(1.15f, 0.44f, 0.14f));

	Material matFlame(glm::vec3(0.96f, 0.62f, 0.28f), 0.90f, 0.0f, 0, glm::vec2(1.0f), SURF_FLAME);
	matFlame.receiveShadow = false;
	matFlame.emissive = (skyMode == 0) ? glm::vec3(0.52f)
		: ((skyMode == 1) ? glm::vec3(0.76f) : glm::vec3(0.88f));

	if (wallMounted) {
		// 锻铁壁挂托架 + 26° 前倾粗木火把柄 + 双铁箍 + 锻铁郁金香火笼 + 竖直向上烈焰
		glm::mat4 mPlate = glm::translate(baseMat, glm::vec3(0.0f, 0.0f, 0.04f * scale));
		mPlate = glm::scale(mPlate, glm::vec3(0.30f * scale, 0.64f * scale, 0.08f * scale));
		renderer.draw(meshCube, mPlate, matIron, false);

		glm::mat4 mArmLo = glm::translate(baseMat, glm::vec3(0.0f, -0.14f * scale, 0.12f * scale));
		mArmLo = glm::scale(mArmLo, glm::vec3(0.12f * scale, 0.08f * scale, 0.20f * scale));
		renderer.draw(meshCube, mArmLo, matIron, false);

		glm::mat4 mArmHi = glm::translate(baseMat, glm::vec3(0.0f, 0.16f * scale, 0.22f * scale));
		mArmHi = glm::scale(mArmHi, glm::vec3(0.14f * scale, 0.10f * scale, 0.28f * scale));
		renderer.draw(meshCube, mArmHi, matIron, false);

		glm::mat4 tilt = glm::translate(baseMat, glm::vec3(0.0f, 0.04f * scale, 0.28f * scale));
		tilt = glm::rotate(tilt, glm::radians(26.0f), glm::vec3(1.0f, 0.0f, 0.0f));

		glm::mat4 mShaft = glm::translate(tilt, glm::vec3(0.0f, 0.02f * scale, 0.0f));
		mShaft = glm::scale(mShaft, glm::vec3(0.075f * scale, 0.86f * scale, 0.075f * scale));
		renderer.draw(meshCylinder, mShaft, matDarkWood, false);

		for (int r = 0; r < 2; r++) {
			glm::mat4 mRing = glm::translate(tilt, glm::vec3(0.0f, (-0.12f + r * 0.40f) * scale, 0.0f));
			mRing = glm::scale(mRing, glm::vec3(0.095f * scale, 0.07f * scale, 0.095f * scale));
			renderer.draw(meshCylinder, mRing, matIron, false);
		}

		glm::mat4 mCup = glm::translate(tilt, glm::vec3(0.0f, 0.42f * scale, 0.0f));
		mCup = glm::scale(mCup, glm::vec3(0.46f * scale, 0.58f * scale, 0.46f * scale));
		renderer.draw(meshTorchCup, mCup, matIron, false);

		glm::mat4 mCoal = glm::translate(tilt, glm::vec3(0.0f, 0.68f * scale, 0.0f));
		mCoal = glm::scale(mCoal, glm::vec3(0.16f * scale, 0.14f * scale, 0.16f * scale));
		if (renderer.isBakingStatic()) cachedTorchEmbers.push_back(mCoal);
		else renderer.draw(meshSphere, mCoal, matEmber, false);

		glm::mat4 mFire = glm::translate(tilt, glm::vec3(0.0f, 0.65f * scale, 0.0f));
		mFire = glm::rotate(mFire, glm::radians(-22.0f), glm::vec3(1.0f, 0.0f, 0.0f));
		mFire = glm::scale(mFire, glm::vec3(0.56f * scale, 0.96f * scale, 0.56f * scale));
		if (renderer.isBakingStatic()) cachedTorchFlames.push_back(mFire);
		else renderer.draw(meshTorchFlame, mFire, matFlame, false);
	}
	else {
		// 落地式石柱锻铁大火把台：石砌基座 + 铁箍立柱 + 巨型郁金香火笼 + 立体活火
		glm::mat4 mBase0 = glm::translate(baseMat, glm::vec3(0.0f, 0.24f, 0.0f));
		mBase0 = glm::scale(mBase0, glm::vec3(1.30f * scale, 0.48f, 1.30f * scale));
		renderer.draw(meshCube, mBase0, matStone, true);

		glm::mat4 mBase1 = glm::translate(baseMat, glm::vec3(0.0f, 0.66f, 0.0f));
		mBase1 = glm::scale(mBase1, glm::vec3(0.95f * scale, 0.36f, 0.95f * scale));
		renderer.draw(meshCube, mBase1, matStone, true);

		glm::mat4 mCol = glm::translate(baseMat, glm::vec3(0.0f, colHeight * 0.5f, 0.0f));
		mCol = glm::scale(mCol, glm::vec3(0.32f * scale, colHeight, 0.32f * scale));
		renderer.draw(meshCylinder, mCol, matStone, true);

		for (int r = 0; r < 3; r++) {
			float ry = colHeight * (0.30f + r * 0.32f);
			glm::mat4 mCollar = glm::translate(baseMat, glm::vec3(0.0f, ry, 0.0f));
			mCollar = glm::scale(mCollar, glm::vec3(0.37f * scale, 0.14f, 0.37f * scale));
			renderer.draw(meshCylinder, mCollar, matIron, false);
		}

		glm::mat4 mCup = glm::translate(baseMat, glm::vec3(0.0f, colHeight - 0.12f, 0.0f));
		mCup = glm::scale(mCup, glm::vec3(0.95f * scale, 1.35f * scale, 0.95f * scale));
		renderer.draw(meshTorchCup, mCup, matIron, true);

		glm::mat4 mCoal = glm::translate(baseMat, glm::vec3(0.0f, colHeight + 0.50f * scale, 0.0f));
		mCoal = glm::scale(mCoal, glm::vec3(0.34f * scale, 0.28f * scale, 0.34f * scale));
		if (renderer.isBakingStatic()) cachedTorchEmbers.push_back(mCoal);
		else renderer.draw(meshSphere, mCoal, matEmber, false);

		glm::mat4 mFire = glm::translate(baseMat, glm::vec3(0.0f, colHeight + 0.45f * scale, 0.0f));
		mFire = glm::scale(mFire, glm::vec3(1.18f * scale, 2.25f * scale, 1.18f * scale));
		if (renderer.isBakingStatic()) cachedTorchFlames.push_back(mFire);
		else renderer.draw(meshTorchFlame, mFire, matFlame, false);
	}
}

void QuidditchScene::drawFireBraziers(SceneRenderer& renderer) const
{
	const glm::vec3 allTorches[8] = {
		MAIN_BRAZIER_POS[0], MAIN_BRAZIER_POS[1], MAIN_BRAZIER_POS[2], MAIN_BRAZIER_POS[3],
		glm::vec3( 69.0f, 0.0f,  7.2f), glm::vec3( 69.0f, 0.0f, -7.2f),
		glm::vec3(-69.0f, 0.0f,  7.2f), glm::vec3(-69.0f, 0.0f, -7.2f)
	};

	for (int i = 0; i < 8; i++) {
		glm::mat4 mT = glm::translate(glm::mat4(1.0f), allTorches[i]);
		float h = (i < 4) ? 6.8f : 4.8f;
		float s = (i < 4) ? 1.35f : 1.05f;
		drawMedievalTorch(renderer, mT, s, false, h);
	}
}

// ---------------------------------------------------------------------
// 6. 禁林精致多级枝干苏格兰松林（粗粝树皮纹理 + 枝桠走势 + 羽化叶脉针叶簇）
//    + 冰川削面花岗岩 + 场外草丛 + 峭壁宏伟霍格沃茨城堡
// ---------------------------------------------------------------------
void QuidditchScene::drawForestAndCastle(SceneRenderer& renderer) const
{
	Material matBark(glm::vec3(0.92f, 0.88f, 0.85f), 0.92f, 0.0f, texTreeBark, glm::vec2(1.0f, 1.0f), SURF_WOOD);
	Material matLeavesA(glm::vec3(0.92f, 0.96f, 0.90f), 0.86f, 0.0f, texPineFoliage, glm::vec2(1.0f, 1.0f), SURF_FOLIAGE);
	matLeavesA.windMode = 5;
	Material matLeavesB(glm::vec3(0.84f, 0.90f, 0.82f), 0.88f, 0.0f, texPineFoliage, glm::vec2(1.0f, 1.0f), SURF_FOLIAGE);
	matLeavesB.windMode = 5;
	Material matRock(glm::vec3(0.56f, 0.57f, 0.60f), 0.90f, 0.0f, texStone, glm::vec2(1.8f, 1.8f), SURF_STONE);
	Material matOutGrass(glm::vec3(0.86f, 0.92f, 0.82f), 0.90f, 0.0f, texGrassBlade, glm::vec2(1.0f), SURF_FOLIAGE);
	matOutGrass.windMode = 4;

	// 48 棵精致多枝干乔木（贴合起伏山坡与黑湖岸线，展现树干纹路、枝桠走向与细腻叶纹）
	for (int i = 0; i < 48; i++) {
		float x = FOREST_TREES[i][0], z = FOREST_TREES[i][1], s = FOREST_TREES[i][2];
		float gy = TriMesh::sampleTerrainHeight(x, z, FLAT_A, FLAT_B) - 0.18f;
		float rot = i * 1.15f;

		glm::mat4 mTree = glm::translate(glm::mat4(1.0f), glm::vec3(x, gy, z));
		mTree = glm::rotate(mTree, rot, glm::vec3(0.0f, 1.0f, 0.0f));
		mTree = glm::scale(mTree, glm::vec3(s));

		if (i % 2 == 0) {
			renderer.draw(meshTreeTrunkA,  mTree, matBark,    true);
			if (renderer.isBakingStatic()) {
				cachedTreeCanopies.push_back({ mTree, 0 });
			}
			else if (!renderer.isShadowPass()) {
				renderer.draw(meshTreeLeavesA, mTree, matLeavesA, false);
			}
		}
		else {
			renderer.draw(meshTreeTrunkB,  mTree, matBark,    true);
			if (renderer.isBakingStatic()) {
				cachedTreeCanopies.push_back({ mTree, 1 });
			}
			else if (!renderer.isShadowPass()) {
				renderer.draw(meshTreeLeavesB, mTree, matLeavesB, false);
			}
		}
	}

	// 22 块冰川削面花岗岩巨石散落于高地山坡与湖岸
	for (int i = 0; i < 22; i++) {
		float x = HIGHLAND_ROCKS[i][0], z = HIGHLAND_ROCKS[i][1], rx = HIGHLAND_ROCKS[i][2], ry = HIGHLAND_ROCKS[i][3];
		float gy = TriMesh::sampleTerrainHeight(x, z, FLAT_A, FLAT_B);
		glm::mat4 mR = glm::translate(glm::mat4(1.0f), glm::vec3(x, gy + ry * 0.25f, z));
		mR = glm::rotate(mR, i * 0.75f, glm::vec3(0.0f, 1.0f, 0.0f));
		mR = glm::scale(mR, glm::vec3(rx, ry, rx * 0.80f));
		renderer.draw(meshRock, mR, matRock, false);
	}

	// 60 丛场外林缘、巨石旁与看台外围草叶簇
	if (!renderer.isShadowPass()) {
		for (int i = 0; i < 60; i++) {
			float gx = 0.0f, gz = 0.0f;
			if (i < 36) {
				// 紧贴每棵近景树根脚点缀野草
				int ti = i % 48;
				float a = i * 2.399f;
				gx = FOREST_TREES[ti][0] + cosf(a) * 1.4f;
				gz = FOREST_TREES[ti][1] + sinf(a) * 1.4f;
			}
			else {
				// 沿看台外圈围栏边点缀自然高地长草
				float a = 2.0f * (float)M_PI * (i - 36) / 24.0f + 0.12f;
				if (fabsf(sinf(a)) < 0.16f) continue;
				gx = 89.2f * cosf(a);
				gz = 60.8f * sinf(a);
			}
			float gy = TriMesh::sampleTerrainHeight(gx, gz, FLAT_A, FLAT_B);
			float gs = 1.25f + 0.65f * (0.5f + 0.5f * sinf(i * 3.1f));
			glm::mat4 mG = glm::translate(glm::mat4(1.0f), glm::vec3(gx, gy - 0.04f, gz));
			mG = glm::rotate(mG, i * 1.1f, glm::vec3(0.0f, 1.0f, 0.0f));
			mG = glm::scale(mG, glm::vec3(gs));
			renderer.draw(meshGrassTuft, mG, matOutGrass, false);
		}
	}

	// ---------- 北侧峭壁宏伟霍格沃茨城堡群（SURF_CASTLE 自动点亮温暖烛光拱窗！） ----------
	Material matCastle(glm::vec3(0.76f, 0.75f, 0.76f), 0.85f, 0.0f, texStone, glm::vec2(7.0f, 7.0f), SURF_CASTLE);
	Material matSlate(glm::vec3(0.62f, 0.68f, 0.76f), 0.60f, 0.08f, texSlate, glm::vec2(5.0f, 5.0f));
	float cz = -175.0f;
	float baseY = TriMesh::sampleTerrainHeight(0.0f, cz, FLAT_A, FLAT_B) - 5.0f;

	glm::mat4 mCliffBase = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, baseY + 11.5f, cz));
	mCliffBase = glm::scale(mCliffBase, glm::vec3(106.0f, 32.0f, 44.0f));
	renderer.draw(meshCube, mCliffBase, matCastle, false);

	glm::mat4 mHall = glm::translate(glm::mat4(1.0f), glm::vec3(-23.0f, baseY + 39.0f, cz + 3.5f));
	mHall = glm::scale(mHall, glm::vec3(46.0f, 27.5f, 23.0f));
	renderer.draw(meshCube, mHall, matCastle, false);

	glm::mat4 mHallRoof = glm::translate(glm::mat4(1.0f), glm::vec3(-23.0f, baseY + 52.5f, cz + 3.5f));
	mHallRoof = glm::scale(mHallRoof, glm::vec3(24.0f, 19.0f, 13.5f));
	renderer.draw(meshSpireQuad, mHallRoof, matSlate, false);

	glm::mat4 mWing = glm::translate(glm::mat4(1.0f), glm::vec3(28.0f, baseY + 37.0f, cz - 2.0f));
	mWing = glm::scale(mWing, glm::vec3(39.0f, 25.0f, 22.0f));
	renderer.draw(meshCube, mWing, matCastle, false);

	const float ct[7][4] = {
		{ -46.0f, cz + 4.5f, 6.4f, 58.0f },
		{ -28.0f, cz - 6.0f, 7.5f, 70.0f },
		{  -3.5f, cz - 4.5f, 10.0f, 90.0f },
		{  14.5f, cz + 6.0f, 6.0f, 62.0f },
		{  29.0f, cz - 8.0f, 7.8f, 78.0f },
		{  48.0f, cz + 2.0f, 6.4f, 56.0f },
		{ -12.0f, cz + 11.0f, 4.8f, 50.0f }
	};
	for (int i = 0; i < 7; i++) {
		float x = ct[i][0], z = ct[i][1], r = ct[i][2], h = ct[i][3];
		glm::mat4 mBody = glm::translate(glm::mat4(1.0f), glm::vec3(x, baseY + h * 0.5f, z));
		mBody = glm::scale(mBody, glm::vec3(r, h, r));
		renderer.draw(meshCylinder, mBody, matCastle, false);

		glm::mat4 mTop = glm::translate(glm::mat4(1.0f), glm::vec3(x, baseY + h, z));
		mTop = glm::scale(mTop, glm::vec3(r * 1.18f, r * 3.5f, r * 1.18f));
		renderer.draw(meshSpireOct, mTop, matSlate, false);
	}

	// 天文塔（霍格沃茨最高标志性细长观测尖塔，带挑出环廊与温暖观测灯窗）
	{
		float ax = 12.0f, az = cz - 12.0f, ah = 104.0f;
		glm::mat4 mAst = glm::translate(glm::mat4(1.0f), glm::vec3(ax, baseY + ah * 0.5f, az));
		mAst = glm::scale(mAst, glm::vec3(6.2f, ah, 6.2f));
		renderer.draw(meshCylinder, mAst, matCastle, false);

		glm::mat4 mGal = glm::translate(glm::mat4(1.0f), glm::vec3(ax, baseY + ah - 6.0f, az));
		mGal = glm::scale(mGal, glm::vec3(8.6f, 5.5f, 8.6f));
		renderer.draw(meshCylinder, mGal, matCastle, false);

		glm::mat4 mAstRoof = glm::translate(glm::mat4(1.0f), glm::vec3(ax, baseY + ah, az));
		mAstRoof = glm::scale(mAstRoof, glm::vec3(7.6f, 29.0f, 7.6f));
		renderer.draw(meshSpireOct, mAstRoof, matSlate, false);
	}

	// 西侧峭壁猫头鹰棚独立尖塔
	{
		float ox = -84.0f, oz = -152.0f;
		float oy = TriMesh::sampleTerrainHeight(ox, oz, FLAT_A, FLAT_B) - 3.0f;
		glm::mat4 mOwl = glm::translate(glm::mat4(1.0f), glm::vec3(ox, oy + 22.0f, oz));
		mOwl = glm::scale(mOwl, glm::vec3(5.8f, 44.0f, 5.8f));
		renderer.draw(meshCylinder, mOwl, matCastle, false);

		glm::mat4 mOwlRoof = glm::translate(glm::mat4(1.0f), glm::vec3(ox, oy + 44.0f, oz));
		mOwlRoof = glm::scale(mOwlRoof, glm::vec3(6.6f, 21.0f, 6.6f));
		renderer.draw(meshSpireOct, mOwlRoof, matSlate, false);
	}

	// 霍格沃茨经典石拱高架廊桥（5 跨哥特拱券横跨峡谷，配中世纪桥柱火把）
	{
		float bz = -156.0f;
		float by = baseY + 26.0f;
		glm::mat4 mDeck = glm::translate(glm::mat4(1.0f), glm::vec3(-52.0f, by, bz));
		mDeck = glm::scale(mDeck, glm::vec3(62.0f, 3.6f, 6.2f));
		renderer.draw(meshCube, mDeck, matCastle, false);
		for (int p = 0; p < 6; p++) {
			float px = -78.0f + p * 10.4f;
			glm::mat4 mPier = glm::translate(glm::mat4(1.0f), glm::vec3(px, by - 14.0f, bz));
			mPier = glm::scale(mPier, glm::vec3(3.2f, 28.0f, 5.6f));
			renderer.draw(meshCube, mPier, matCastle, false);

			glm::mat4 mBridgeTorch = glm::translate(glm::mat4(1.0f), glm::vec3(px, by + 1.8f, bz + 2.8f));
			drawMedievalTorch(renderer, mBridgeTorch, 0.85f, false, 1.8f);
		}
	}

	// 黑湖畔城堡峭壁脚下的霍格沃茨船屋（带温暖码头火把倒映在黑湖上）
	{
		glm::vec3 bp(-24.0f, -1.6f, -148.0f);
		glm::mat4 mBh = glm::translate(glm::mat4(1.0f), bp + glm::vec3(0.0f, 4.2f, 0.0f));
		mBh = glm::scale(mBh, glm::vec3(12.5f, 8.4f, 10.0f));
		renderer.draw(meshCube, mBh, matCastle, false);

		glm::mat4 mBhRoof = glm::translate(glm::mat4(1.0f), bp + glm::vec3(0.0f, 8.4f, 0.0f));
		mBhRoof = glm::scale(mBhRoof, glm::vec3(7.4f, 6.5f, 5.8f));
		renderer.draw(meshSpireQuad, mBhRoof, matSlate, false);

		glm::mat4 mDockTorch = glm::translate(glm::mat4(1.0f), bp + glm::vec3(0.0f, 1.4f, 5.5f));
		drawMedievalTorch(renderer, mDockTorch, 1.0f, false, 2.2f);
	}
}

// ---------------------------------------------------------------------
// 7. 电影 1:1 拟真光轮 2000 飞天扫帚
//    （流线曲线抛光桃花心木柄 + 金色鼻帽与铭牌双箍 + 皮革握垫 + 铆钉双铜束环 + 折角黄铜脚蹬 + 多层斜切桦木细枝尾刷）
// ---------------------------------------------------------------------
void QuidditchScene::drawBroomModel(SceneRenderer& renderer, const glm::mat4& broomRoot) const
{
	Material matShaft(glm::vec3(0.76f, 0.48f, 0.34f), 0.22f, 0.06f, texBroom, glm::vec2(1.0f, 1.0f));
	Material matLeather(glm::vec3(0.24f, 0.14f, 0.09f), 0.72f, 0.04f, texRobe, glm::vec2(1.5f, 1.5f));
	Material matGold(glm::vec3(0.92f, 0.74f, 0.28f), 0.20f, 0.95f);
	Material matAgedBrass(glm::vec3(0.74f, 0.56f, 0.22f), 0.32f, 0.90f);
	Material matTwig(glm::vec3(0.42f, 0.27f, 0.14f), 0.84f, 0.0f, texWood, glm::vec2(2.5f, 2.5f));

	glm::mat4 root = glm::scale(broomRoot, glm::vec3(broom.scale));

	// 1. 流线 S 微弯抛光桃花心木扫帚柄
	renderer.draw(meshBroomShaft, root, matShaft, true);

	// 2. 扫帚前端金属流线鼻帽 + 标志性“Nimbus 2000”金色铭牌双饰环（第一人称视角清晰可见）
	{
		glm::mat4 mNose = glm::translate(root, glm::vec3(0.0f, 0.020f, 1.46f));
		mNose = glm::scale(mNose, glm::vec3(0.026f, 0.028f, 0.048f));
		renderer.draw(meshSphere, mNose, matGold, true);

		// 铭牌镶嵌金环（前窄环 + 暗金铭牌袖筒 + 后窄环）
		const float ringZ[2] = { 1.13f, 1.25f };
		const float ringY[2] = { 0.064f, 0.050f };
		const float ringR[2] = { 0.0365f, 0.0335f };
		for (int k = 0; k < 2; k++) {
			glm::mat4 mR = glm::translate(root, glm::vec3(0.0f, ringY[k], ringZ[k]));
			mR = glm::rotate(mR, (float)M_PI * 0.5f, glm::vec3(1.0f, 0.0f, 0.0f));
			mR = glm::scale(mR, glm::vec3(ringR[k], 0.022f, ringR[k] * 1.08f));
			renderer.draw(meshCylinder, mR, matGold, true);
		}
		glm::mat4 mPlate = glm::translate(root, glm::vec3(0.0f, 0.057f, 1.19f));
		mPlate = glm::rotate(mPlate, (float)M_PI * 0.5f + glm::radians(6.0f), glm::vec3(1.0f, 0.0f, 0.0f));
		mPlate = glm::scale(mPlate, glm::vec3(0.033f, 0.11f, 0.036f));
		renderer.draw(meshCylinder, mPlate, matAgedBrass, true);
	}

	// 3. 前握柄做旧棕色缠皮握垫（手掌抓握处细节）
	{
		glm::mat4 mGrip = glm::translate(root, glm::vec3(0.0f, 0.015f, 0.42f));
		mGrip = glm::rotate(mGrip, (float)M_PI * 0.5f - glm::radians(8.0f), glm::vec3(1.0f, 0.0f, 0.0f));
		mGrip = glm::scale(mGrip, glm::vec3(0.048f, 0.24f, 0.052f));
		renderer.draw(meshCylinder, mGrip, matLeather, true);
	}

	// 4. 双道做旧黄铜细枝捆扎束环 + 环周黄铜铆钉
	const float bandZ[2] = { -0.85f, -0.98f };
	const float bandY[2] = {  0.022f,  0.014f };
	const float bandR[2] = {  0.062f,  0.084f };
	for (int k = 0; k < 2; k++) {
		glm::mat4 mBand = glm::translate(root, glm::vec3(0.0f, bandY[k], bandZ[k]));
		mBand = glm::rotate(mBand, (float)M_PI * 0.5f, glm::vec3(1.0f, 0.0f, 0.0f));
		mBand = glm::scale(mBand, glm::vec3(bandR[k], 0.052f, bandR[k] * 1.08f));
		renderer.draw(meshCylinder, mBand, matAgedBrass, true);

		// 束环两侧金色卷边凸缘与铆钉
		for (int rv = 0; rv < 6; rv++) {
			float ra = rv * (float)M_PI / 3.0f;
			glm::mat4 mRiv = glm::translate(root, glm::vec3(cosf(ra) * bandR[k], bandY[k] + sinf(ra) * bandR[k] * 1.08f, bandZ[k]));
			mRiv = glm::scale(mRiv, glm::vec3(0.0085f));
			renderer.draw(meshSphere, mRiv, matGold, false);
		}
	}

	// 5. 光轮 2000 标志性中置抱箍 + 折角精细黄铜脚蹬支架与脚踏板
	{
		glm::mat4 mClamp = glm::translate(root, glm::vec3(0.0f, -0.026f, -0.22f));
		mClamp = glm::rotate(mClamp, (float)M_PI * 0.5f, glm::vec3(1.0f, 0.0f, 0.0f));
		mClamp = glm::scale(mClamp, glm::vec3(0.050f, 0.075f, 0.054f));
		renderer.draw(meshCylinder, mClamp, matAgedBrass, true);

		for (int s = -1; s <= 1; s += 2) {
			// 上段斜向支架
			glm::mat4 mArm1 = glm::translate(root, glm::vec3(s * 0.075f, -0.145f, -0.23f));
			mArm1 = glm::rotate(mArm1, glm::radians(s * 28.0f), glm::vec3(0.0f, 0.0f, 1.0f));
			mArm1 = glm::rotate(mArm1, glm::radians(-6.0f), glm::vec3(1.0f, 0.0f, 0.0f));
			mArm1 = glm::scale(mArm1, glm::vec3(0.015f, 0.24f, 0.018f));
			renderer.draw(meshCube, mArm1, matAgedBrass, true);

			// 折角关节球
			glm::mat4 mJoint = glm::translate(root, glm::vec3(s * 0.138f, -0.245f, -0.25f));
			mJoint = glm::scale(mJoint, glm::vec3(0.018f));
			renderer.draw(meshSphere, mJoint, matGold, true);

			// 下段垂向蹬臂
			glm::mat4 mArm2 = glm::translate(root, glm::vec3(s * 0.155f, -0.295f, -0.255f));
			mArm2 = glm::rotate(mArm2, glm::radians(s * 12.0f), glm::vec3(0.0f, 0.0f, 1.0f));
			mArm2 = glm::scale(mArm2, glm::vec3(0.014f, 0.11f, 0.016f));
			renderer.draw(meshCube, mArm2, matAgedBrass, true);

			// 水平黄铜踏板（带防滑底托，与骑乘皮靴自然贴合）
			glm::mat4 mPlate = glm::translate(root, glm::vec3(s * 0.195f, -0.340f, -0.255f));
			mPlate = glm::scale(mPlate, glm::vec3(0.11f, 0.016f, 0.056f));
			renderer.draw(meshCube, mPlate, matGold, true);
		}
	}

	// 6. 多层次斜切天然桦木细枝尾刷（内束深沟槽 + 外层 28 根微散细枝梢）
	glm::mat4 mTail = glm::translate(root, glm::vec3(0.0f, 0.022f, -0.85f));
	renderer.draw(meshBroomTail, mTail, matTwig, true);
}

void QuidditchScene::drawParkedBroom(SceneRenderer& renderer) const
{
	float hover = 0.09f * sin(elapsedTime * 2.6f);
	glm::mat4 root(1.0f);
	root = glm::translate(root, broom.pos + glm::vec3(0.0f, hover, 0.0f));
	root = glm::rotate(root, broom.yaw, glm::vec3(0.0f, 1.0f, 0.0f));
	root = glm::rotate(root, glm::radians(-7.0f), glm::vec3(1.0f, 0.0f, 0.0f));
	drawBroomModel(renderer, root);

	// 精致内敛的淡金魔法地面召唤符文环（HDR 柔光泛光，不突兀）
	if (!renderer.isShadowPass()) {
		bool nearNow = (horizontalDistToBroom() <= 3.8f);
		float glow = 0.78f + 0.22f * sin(elapsedTime * 4.2f);
		Material matHalo(glm::vec3(0.95f, 0.80f, 0.35f), 0.3f, 0.8f);
		matHalo.receiveShadow = false;
		matHalo.emissive = (nearNow ? glm::vec3(2.4f, 1.75f, 0.48f) : glm::vec3(0.75f, 1.25f, 1.65f)) * glow;

		glm::mat4 mRing(1.0f);
		mRing = glm::translate(mRing, glm::vec3(broom.pos.x, 0.05f, broom.pos.z));
		mRing = glm::rotate(mRing, elapsedTime * 0.9f, glm::vec3(0.0f, 1.0f, 0.0f));
		mRing = glm::rotate(mRing, (float)M_PI * 0.5f, glm::vec3(1.0f, 0.0f, 0.0f));
		float r = nearNow ? 0.36f : 0.30f;
		mRing = glm::scale(mRing, glm::vec3(r, r, 0.10f));
		renderer.draw(meshTorus, mRing, matHalo, false);
	}
}

// 辅助函数：构造将局部 -Y 轴对齐到指定世界/局部向量 dir 的刚体矩阵（用于无缝肢体关节对齐）
static glm::mat4 alignNegY(const glm::vec3& origin, const glm::vec3& dir, const glm::vec3& hintFwd)
{
	glm::vec3 down = glm::normalize(dir);
	glm::vec3 up = -down;
	glm::vec3 right = glm::cross(up, hintFwd);
	if (glm::length(right) < 1e-4f) right = glm::cross(up, glm::vec3(1, 0, 0));
	right = glm::normalize(right);
	glm::vec3 fwd = glm::cross(right, up);
	glm::mat4 m(1.0f);
	m[0] = glm::vec4(right, 0.0f);
	m[1] = glm::vec4(up, 0.0f);
	m[2] = glm::vec4(fwd, 0.0f);
	m[3] = glm::vec4(origin, 1.0f);
	return m;
}

// ---------------------------------------------------------------------
// 8A. 写实自然 5 层地面步行巫师（去五官柔和头型 + 球帽无缝四肢 + 自然步态躯干扭转）
// ---------------------------------------------------------------------
// ---------------------------------------------------------------------
// 8. 计算写实 12 骨骼蒙皮主角的自然站立、行走、跑步与御帚姿态（无巫师帽）
// ---------------------------------------------------------------------
void QuidditchScene::computeHeroPose(glm::mat4 outBones[12], bool riding, float& outPelvisBounce) const
{
	glm::vec3 rotDeg[12];
	for (int i = 0; i < 12; i++) rotDeg[i] = glm::vec3(0.0f);
	outPelvisBounce = 0.0f;

	const auto& bones = meshHeroes[activeHeroIdx].getBones();
	if (bones.size() < 12) {
		for (int i = 0; i < 12; i++) outBones[i] = glm::mat4(1.0f);
		return;
	}

	if (riding) {
		// 跨骑光轮 2000 写实御帚姿态（三主角通用：压低前倾、双手贴握前柄、双膝弯曲贴合脚蹬、右臂施法前指）
		float speedRatio = glm::clamp((wizard.currentSpeed - 4.0f) / (maxWizardSpeed() - 4.0f), 0.0f, 1.0f);
		float castRaise  = glm::clamp(spell.castAnim / 0.36f, 0.0f, 1.0f);
		if (snitch.phase == SNITCH_PULLING) castRaise = glm::max(castRaise, 0.78f);

		float breath = 1.4f * sinf(elapsedTime * 2.4f);
		float aeroLean = 10.0f * speedRatio;
		float robeFlutter = (4.5f + 3.5f * speedRatio) * sinf(elapsedTime * (7.5f + 6.5f * speedRatio));

		rotDeg[0]  = glm::vec3(12.0f + 3.0f * speedRatio, 0.0f, 0.0f);
		rotDeg[1]  = glm::vec3(32.0f + aeroLean + breath, 0.0f, 0.0f);
		rotDeg[2]  = glm::vec3(-32.0f - aeroLean * 0.85f - breath * 0.5f, 0.0f, 0.0f);
		rotDeg[3]  = glm::vec3(-54.0f, -18.0f, -22.0f);
		rotDeg[4]  = glm::vec3(-24.0f, 0.0f, 0.0f);
		rotDeg[5]  = glm::vec3(-48.0f - 28.0f * castRaise, 18.0f - 16.0f * castRaise, 22.0f - 12.0f * castRaise);
		rotDeg[6]  = glm::vec3(-26.0f + 16.0f * castRaise, 0.0f, 0.0f);
		rotDeg[7]  = glm::vec3(-48.0f, 0.0f,  17.0f);
		rotDeg[8]  = glm::vec3( 94.0f, 0.0f,  0.0f);
		rotDeg[9]  = glm::vec3(-48.0f, 0.0f, -17.0f);
		rotDeg[10] = glm::vec3( 94.0f, 0.0f,  0.0f);
		rotDeg[11] = glm::vec3( 42.0f + 14.0f * speedRatio + robeFlutter, 0.0f, 0.0f);
	}
	else {
		float speedAbs = fabsf(wizard.currentSpeed);
		float moveAmt  = glm::clamp(speedAbs / 4.2f, 0.0f, 1.0f);
		float runT     = glm::clamp(wizard.runBlend, 0.0f, 1.0f) * moveAmt;
		float walkT    = moveAmt * (1.0f - wizard.runBlend);
		float idleBreath = sinf(elapsedTime * 2.0f);

		float ph = wizard.walkPhase;
		float s  = sinf(ph);
		float absS = fabsf(s);
		float sKneeL = glm::max(0.0f, sinf(ph - 0.55f));
		float sKneeR = glm::max(0.0f, -sinf(ph - 0.55f));

		outPelvisBounce = walkT * (0.026f * absS) + runT * (0.048f * absS);

		// 骨盆与脊柱自然反向扭转、前倾、稳定头部平衡
		float hipYaw   = (walkT * 4.0f + runT * 6.5f) * s;
		float torsoYaw = -(walkT * 5.0f + runT * 8.5f) * s;
		float fwdLean  = walkT * 2.5f + runT * 13.5f + (1.0f - moveAmt) * (0.8f * idleBreath);

		rotDeg[0] = glm::vec3(runT * 3.0f, hipYaw, 0.0f);
		rotDeg[1] = glm::vec3(fwdLean, torsoYaw, 0.0f);
		rotDeg[2] = glm::vec3(-fwdLean * 0.65f, -torsoYaw * 0.45f + (1.0f - moveAmt) * 2.2f * sinf(elapsedTime * 0.9f), 0.0f);

		// 双臂柔和自然垂落体侧 (-6/+6°)，对侧协调摆臂（左腿前迈时右臂前摆）
		float armAmp   = walkT * 19.0f + runT * 36.0f;
		float armRelax = 6.0f;
		float elbBase  = -(6.0f + walkT * 10.0f + runT * 48.0f);
		float elbDynL  = -(walkT * 9.0f + runT * 18.0f) * glm::max(0.0f,  s);
		float elbDynR  = -(walkT * 9.0f + runT * 18.0f) * glm::max(0.0f, -s);

		rotDeg[3] = glm::vec3(-armAmp * s + (1.0f - moveAmt) * 1.2f * idleBreath, 0.0f, -armRelax);
		rotDeg[4] = glm::vec3(elbBase + elbDynL, 0.0f, 0.0f);
		rotDeg[5] = glm::vec3( armAmp * s + (1.0f - moveAmt) * 1.2f * idleBreath, 0.0f,  armRelax);
		rotDeg[6] = glm::vec3(elbBase + elbDynR, 0.0f, 0.0f);

		// 双腿迈步（+Z前向时 -rx 前抬、+rx 后蹬、+knee 膝后屈）
		float thighAmp = walkT * 22.0f + runT * 36.0f;
		float kneeAmp  = walkT * 30.0f + runT * 54.0f;
		float kneeFloor = walkT * 4.0f + runT * 10.0f;

		rotDeg[7]  = glm::vec3( thighAmp * s, 0.0f, 0.0f);
		rotDeg[8]  = glm::vec3(kneeFloor + kneeAmp * sKneeL, 0.0f, 0.0f);
		rotDeg[9]  = glm::vec3(-thighAmp * s, 0.0f, 0.0f);
		rotDeg[10] = glm::vec3(kneeFloor + kneeAmp * sKneeR, 0.0f, 0.0f);

		// 长袍下摆随步伐与跑动自然轻拂后飘
		rotDeg[11] = glm::vec3(walkT * (4.0f + 4.0f * absS) + runT * (13.0f + 5.0f * absS), 0.0f, 0.0f);
	}

	for (int b = 0; b < 12; b++) {
		const glm::vec3& h = bones[b].restHead;
		glm::mat4 R(1.0f);
		R = glm::rotate(R, glm::radians(rotDeg[b].z), glm::vec3(0.0f, 0.0f, 1.0f));
		R = glm::rotate(R, glm::radians(rotDeg[b].y), glm::vec3(0.0f, 1.0f, 0.0f));
		R = glm::rotate(R, glm::radians(rotDeg[b].x), glm::vec3(1.0f, 0.0f, 0.0f));
		glm::mat4 localM = glm::translate(glm::mat4(1.0f), h) * R * glm::translate(glm::mat4(1.0f), -h);
		int p = bones[b].parent;
		outBones[b] = (p >= 0 && p < b) ? (outBones[p] * localM) : localM;
	}
}

void QuidditchScene::drawWizardWalking(SceneRenderer& renderer, bool hideSelfInFP) const
{
	if (hideSelfInFP) return;
	if (renderer.isShadowPass() && lastViewMode == VIEW_FIRST_PERSON) return;

	if (meshHeroes[activeHeroIdx].isSkinned() && texHeroes[activeHeroIdx] != 0) {
		glm::mat4 boneMats[12];
		float pelvisBounce = 0.0f;
		computeHeroPose(boneMats, false, pelvisBounce);

		glm::mat4 model(1.0f);
		model = glm::translate(model, wizard.pos + glm::vec3(0.0f, pelvisBounce, 0.0f));
		model = glm::rotate(model, wizard.yaw, glm::vec3(0.0f, 1.0f, 0.0f));

		Material matHero(glm::vec3(0.98f, 0.97f, 0.96f), 0.85f, 0.0f, texHeroes[activeHeroIdx], glm::vec2(1.0f), SURF_STANDARD);
		matHero.receiveShadow = false;
		renderer.drawSkinned(meshHeroes[activeHeroIdx], model, matHero, boneMats, 12, true);
		return;
	}
}

void QuidditchScene::drawWizardOnBroom(SceneRenderer& renderer, bool hideSelfInFP) const
{
	MatrixStack ms;
	// L1：光轮 2000 扫帚根节点（第一人称画面下将木柄前端优雅纳入下方视野，提供清晰飞行方向与压弯参照）
	glm::mat4 broomBase = getWizardRidingBaseMatrix();
	glm::mat4 broomDrawM = broomBase;
	if (hideSelfInFP) {
		broomDrawM = glm::translate(broomBase, glm::vec3(0.0f, 0.25f, 0.28f));
		broomDrawM = glm::rotate(broomDrawM, glm::radians(-4.5f), glm::vec3(1.0f, 0.0f, 0.0f));
	}
	drawBroomModel(renderer, broomDrawM);

	if (hideSelfInFP) {
		drawFirstPersonWand(renderer);
		return;
	}
	if (renderer.isShadowPass() && lastViewMode == VIEW_FIRST_PERSON) return;

	if (meshHeroes[activeHeroIdx].isSkinned() && texHeroes[activeHeroIdx] != 0) {
		glm::mat4 boneMats[12];
		float pelvisBounce = 0.0f;
		computeHeroPose(boneMats, true, pelvisBounce);

		glm::mat4 mHero = glm::translate(broomBase, glm::vec3(0.0f, -0.73f * broom.scale, -0.14f * broom.scale));
		Material matHero(glm::vec3(0.98f, 0.97f, 0.96f), 0.85f, 0.0f, texHeroes[activeHeroIdx], glm::vec2(1.0f), SURF_STANDARD);
		matHero.receiveShadow = false;
		renderer.drawSkinned(meshHeroes[activeHeroIdx], mHero, matHero, boneMats, 12, true);

		// 跟飞/外视角下右手同步持握雕刻魔杖并随施法前指
		glm::vec3 handW = glm::vec3(mHero * boneMats[6] * glm::vec4(-0.415f, 0.815f, 0.025f, 1.0f));
		glm::vec3 broomFwd   = glm::normalize(glm::vec3(broomBase * glm::vec4(0.0f, 0.0f, 1.0f, 0.0f)));
		glm::vec3 broomUp    = glm::normalize(glm::vec3(broomBase * glm::vec4(0.0f, 1.0f, 0.0f, 0.0f)));
		glm::vec3 broomRight = glm::normalize(glm::cross(broomFwd, broomUp));
		float castRaise = glm::clamp(spell.castAnim / 0.36f, 0.0f, 1.0f);
		if (snitch.phase == SNITCH_PULLING) castRaise = glm::max(castRaise, 0.78f);
		glm::vec3 wandDir = glm::normalize(broomFwd + broomRight * 0.16f + broomUp * (0.24f + 0.14f * castRaise));
		if (snitch.phase == SNITCH_PULLING && glm::length(snitch.pos - handW) > 0.2f) {
			wandDir = glm::normalize(glm::mix(wandDir, glm::normalize(snitch.pos - handW), 0.55f));
		}
		glm::mat4 mWand = alignZDir(handW, wandDir, 1.0f, 1.0f);
		Material matWandWood(glm::vec3(0.40f, 0.23f, 0.13f), 0.36f, 0.08f, texBroom, glm::vec2(1.0f));
		renderer.draw(meshWand, mWand, matWandWood, true);
	}
}

// ---------------------------------------------------------------------
// 8C. 第一人称右下方雕刻魔杖（平时自然微斜持握，施法时前指抖腕 + 锁敌微光提示）
// ---------------------------------------------------------------------
glm::mat4 QuidditchScene::computeFirstPersonWandMatrix(glm::vec3& outTipWorld) const
{
	glm::vec3 wPos, headPos, aimFwd, baseUp;
	float wYaw = 0.0f;
	getWizardCameraBasis(wPos, wYaw, headPos, aimFwd, baseUp);
	glm::vec3 camUp    = glm::normalize(baseUp - aimFwd * glm::dot(baseUp, aimFwd));
	glm::vec3 camRight = glm::normalize(glm::cross(aimFwd, camUp));
	glm::vec3 trueUp   = glm::cross(camRight, aimFwd);

	// 施法前指抖腕插值曲线（牵引金色飞贼期间稳稳前指）
	float flick = 0.0f;
	if (spell.castAnim > 0.0f) {
		float p = 1.0f - spell.castAnim / 0.48f;
		if (p < 0.22f) flick = sinf((p / 0.22f) * (float)M_PI * 0.5f);
		else           flick = cosf(((p - 0.22f) / 0.78f) * (float)M_PI * 0.5f);
		flick = glm::clamp(flick, 0.0f, 1.0f);
	}
	if (snitch.phase == SNITCH_PULLING) {
		flick = glm::max(flick, 0.68f);
	}

	float swayX = 0.008f * sinf(elapsedTime * 2.5f) - wizard.roll * 0.055f;
	float swayY = 0.007f * cosf(elapsedTime * 3.1f);

	glm::vec3 origin = headPos
		+ camRight * (0.295f - 0.055f * flick + swayX)
		+ trueUp   * (-0.215f + 0.048f * flick + swayY)
		+ aimFwd   * (0.39f + 0.13f * flick);

	glm::vec3 wandDir = glm::normalize(
		aimFwd
		- camRight * (0.28f - 0.14f * flick)
		+ trueUp   * (0.14f + 0.08f * flick));

	// 牵引时杖尖微微朝向被拉近的金色飞贼，使白色牵引线自然顺畅
	if (snitch.phase == SNITCH_PULLING) {
		glm::vec3 toS = snitch.pos - origin;
		if (glm::length(toS) > 0.2f) {
			wandDir = glm::normalize(glm::mix(wandDir, glm::normalize(toS), 0.55f));
		}
	}

	outTipWorld = origin + wandDir * 0.44f;
	return alignZDir(origin, wandDir, 1.0f, 1.0f);
}

glm::vec3 QuidditchScene::getWandTipWorldPos(ViewMode viewMode) const
{
	if (viewMode == VIEW_FIRST_PERSON) {
		glm::vec3 tip(0.0f);
		computeFirstPersonWandMatrix(tip);
		return tip;
	}
	glm::mat4 broomBase = getWizardRidingBaseMatrix();
	if (meshHeroes[activeHeroIdx].isSkinned() && meshHeroes[activeHeroIdx].getBones().size() >= 12) {
		glm::mat4 boneMats[12];
		float pelvisBounce = 0.0f;
		computeHeroPose(boneMats, true, pelvisBounce);
		glm::mat4 mHero = glm::translate(broomBase, glm::vec3(0.0f, -0.73f * broom.scale, -0.14f * broom.scale));
		glm::vec3 handW = glm::vec3(mHero * boneMats[6] * glm::vec4(-0.415f, 0.815f, 0.025f, 1.0f));
		glm::vec3 broomFwd   = glm::normalize(glm::vec3(broomBase * glm::vec4(0.0f, 0.0f, 1.0f, 0.0f)));
		glm::vec3 broomUp    = glm::normalize(glm::vec3(broomBase * glm::vec4(0.0f, 1.0f, 0.0f, 0.0f)));
		glm::vec3 broomRight = glm::normalize(glm::cross(broomFwd, broomUp));
		float castRaise = glm::clamp(spell.castAnim / 0.36f, 0.0f, 1.0f);
		if (snitch.phase == SNITCH_PULLING) castRaise = glm::max(castRaise, 0.78f);
		glm::vec3 wandDir = glm::normalize(broomFwd + broomRight * 0.16f + broomUp * (0.24f + 0.14f * castRaise));
		if (snitch.phase == SNITCH_PULLING && glm::length(snitch.pos - handW) > 0.2f) {
			wandDir = glm::normalize(glm::mix(wandDir, glm::normalize(snitch.pos - handW), 0.55f));
		}
		return handW + wandDir * 0.44f;
	}
	glm::vec3 handW = glm::vec3(broomBase * glm::vec4(-0.26f, 0.48f, 0.62f, 1.0f));
	glm::vec3 aimFwd(cosf(wizard.aimPitch) * sinf(wizard.yaw),
					 sinf(wizard.aimPitch),
					 cosf(wizard.aimPitch) * cosf(wizard.yaw));
	return handW + aimFwd * 0.44f;
}

void QuidditchScene::drawFirstPersonWand(SceneRenderer& renderer) const
{
	glm::vec3 tipWorld(0.0f);
	glm::mat4 mWand = computeFirstPersonWandMatrix(tipWorld);

	Material matWandWood(glm::vec3(0.40f, 0.23f, 0.13f), 0.36f, 0.08f, texBroom, glm::vec2(1.0f));
	Material matBrass(glm::vec3(0.88f, 0.70f, 0.26f), 0.24f, 0.92f);

	renderer.draw(meshWand, mWand, matWandWood, false);

	// 握柄前缘古金雕饰环
	glm::mat4 mCollar = glm::translate(mWand, glm::vec3(0.0f, 0.0f, 0.115f));
	mCollar = glm::rotate(mCollar, (float)M_PI * 0.5f, glm::vec3(1.0f, 0.0f, 0.0f));
	mCollar = glm::scale(mCollar, glm::vec3(0.0135f, 0.014f, 0.0135f));
	renderer.draw(meshCylinder, mCollar, matBrass, false);
}

// ---------------------------------------------------------------------
// 9. 参照素材《金色飞贼.jpg》还原金色飞贼：
//    暖古铜香槟金层叠弧纹球核 + 古铜金弧形前缘主翼骨 + 象牙香槟流线 V 缺口修长薄翼
// ---------------------------------------------------------------------
void QuidditchScene::drawGoldenSnitch(SceneRenderer& renderer) const
{
	// 视锥裁剪：当 4 万面蒙皮金色飞贼在镜头视野之外（第一视角中约 80% 时间位于身后）直接跳过蒙皮绘制
	if (!renderer.isShadowPass() && !renderer.isSphereVisible(snitch.pos, 2.4f)) return;
	if (renderer.isShadowPass()) return;

	// 做旧沧桑古铜色包浆球核（亚光氧化青铜质感 + 深黑褐蚀刻凹槽）
	Material matSnitchBody(glm::vec3(0.86f, 0.76f, 0.64f), 0.39f, 0.84f, texGold);
	matSnitchBody.emissive = (skyMode == 2) ? glm::vec3(0.18f, 0.11f, 0.05f) : glm::vec3(0.04f, 0.025f, 0.010f);

	// 陈旧暗古铜机械翼座与弧形前缘主翼骨
	Material matGoldMetal(glm::vec3(0.52f, 0.35f, 0.19f), 0.42f, 0.85f);
	matGoldMetal.emissive = (skyMode == 2) ? glm::vec3(0.14f, 0.085f, 0.035f) : glm::vec3(0.03f, 0.018f, 0.007f);

	// 泛旧羊皮古铜象牙薄翼（略带岁月泛黄暗沉感，与做旧古铜球核协调统一）
	Material matWingIvory(glm::vec3(0.82f, 0.74f, 0.59f), 0.50f, 0.18f);
	matWingIvory.emissive = (skyMode == 2) ? glm::vec3(0.28f, 0.24f, 0.17f) : glm::vec3(0.08f, 0.07f, 0.05f);

	MatrixStack ms;
	// L1：空间飞行锚点（捕获拉至眼前时与 1.88m 主角掌心比例协调）
	glm::mat4 model(1.0f);
	model = glm::translate(model, snitch.pos);
	model = glm::rotate(model, snitch.yaw, glm::vec3(0.0f, 1.0f, 0.0f));
	if (snitch.phase == SNITCH_CAUGHT) {
		model = glm::rotate(model, glm::radians(14.0f * sinf(elapsedTime * 2.2f)), glm::vec3(1.0f, 0.0f, 0.0f));
		model = glm::rotate(model, glm::radians(10.0f * cosf(elapsedTime * 1.7f)), glm::vec3(0.0f, 0.0f, 1.0f));
	}
	else {
		model = glm::rotate(model, glm::radians(10.0f * sinf(elapsedTime * 5.2f)), glm::vec3(0.0f, 0.0f, 1.0f));
	}

	// 优先使用 3D 骨骼蒙皮金色飞贼模型（核心金球 + 双翼独立高频扇动，按人物比例精准缩小）
	if (meshSnitchModel.isSkinned() && texSnitchModel != 0 && meshSnitchModel.getBones().size() >= 3) {
		const auto& sbones = meshSnitchModel.getBones();
		float freq = (snitch.phase == SNITCH_CAUGHT) ? 24.0f : 42.0f;
		float amp  = (snitch.phase == SNITCH_CAUGHT) ? 22.0f : 28.0f;
		float flapInner = glm::radians(amp * sinf(elapsedTime * freq));
		float flapTwist = glm::radians(8.0f * cosf(elapsedTime * freq));

		glm::mat4 boneMats[3];
		boneMats[0] = glm::mat4(1.0f);
		for (int w = 1; w <= 2; w++) {
			float side = (w == 1) ? 1.0f : -1.0f;
			const glm::vec3& h = sbones[w].restHead;
			glm::mat4 R(1.0f);
			R = glm::rotate(R, side * flapInner, glm::vec3(0.0f, 0.0f, 1.0f));
			R = glm::rotate(R, flapTwist, glm::vec3(1.0f, 0.0f, 0.0f));
			boneMats[w] = glm::translate(glm::mat4(1.0f), h) * R * glm::translate(glm::mat4(1.0f), -h);
		}

		bool isFP = (lastViewMode == VIEW_FIRST_PERSON);
		float snitchScale = (snitch.phase == SNITCH_CAUGHT)
			? (isFP ? 0.52f : 0.24f)
			: (isFP ? 1.15f : 0.56f);
		model = glm::scale(model, glm::vec3(snitchScale));

		Material matSnitch(glm::vec3(1.0f, 0.96f, 0.88f), 0.30f, 0.82f, texSnitchModel, glm::vec2(1.0f), SURF_STANDARD);
		matSnitch.receiveShadow = false;
		matSnitch.emissive = (skyMode == 2) ? glm::vec3(0.22f, 0.16f, 0.08f) : glm::vec3(0.06f, 0.04f, 0.02f);
		renderer.drawSkinned(meshSnitchModel, model, matSnitch, boneMats, 3, false);
		return;
	}

	float snitchScale = (snitch.phase == SNITCH_CAUGHT) ? 0.76f : 1.52f;
	model = glm::scale(model, glm::vec3(snitchScale));

	// L2：物理浮雕弧纹古金球核（翼座凹窝严格锁定在 ±X 与翅膀铰链对齐）
	ms.push(model);
	{
		glm::mat4 mBall = glm::scale(glm::mat4(1.0f), glm::vec3(0.275f));
		renderer.draw(meshSnitchBody, model * mBall, matSnitchBody, true);

		// 左右两侧精细古铜金翼座枢轴
		for (int side = -1; side <= 1; side += 2) {
			glm::mat4 mSock = glm::translate(model, glm::vec3(side * 0.260f, 0.015f, 0.0f));
			mSock = glm::rotate(mSock, (float)M_PI * 0.5f, glm::vec3(0.0f, 0.0f, 1.0f));
			mSock = glm::scale(mSock, glm::vec3(0.052f, 0.032f, 0.052f));
			renderer.draw(meshCylinder, mSock, matGoldMetal, true);

			glm::mat4 mPin = glm::translate(model, glm::vec3(side * 0.285f, 0.015f, 0.0f));
			mPin = glm::scale(mPin, glm::vec3(0.026f, 0.026f, 0.026f));
			renderer.draw(meshSphere, mPin, matGoldMetal, true);
		}
	}

	// L3：参照《金色飞贼.jpg》一体化修长镰刀翼（大展弦比优雅舒展 + 实时高频气动扑动与扭转）
	float freq = (snitch.phase == SNITCH_CAUGHT) ? 24.0f : 42.0f;
	float amp  = (snitch.phase == SNITCH_CAUGHT) ? 26.0f : 40.0f;
	float flapInner = glm::radians(amp * sinf(elapsedTime * freq));
	float flapTwist = glm::radians(13.0f * cosf(elapsedTime * freq));

	for (int side = -1; side <= 1; side += 2) {
		ms.push(model);
		glm::mat4 w1 = glm::translate(model, glm::vec3(side * 0.275f, 0.022f, -0.005f));
		w1 = glm::rotate(w1, side * flapInner, glm::vec3(0.0f, 0.0f, 1.0f));
		w1 = glm::rotate(w1, flapTwist, glm::vec3(1.0f, 0.0f, 0.0f));
		w1 = glm::rotate(w1, -side * glm::radians(12.0f), glm::vec3(0.0f, 1.0f, 0.0f));
		w1 = glm::rotate(w1, side * glm::radians(11.0f), glm::vec3(0.0f, 0.0f, 1.0f));
		{
			glm::mat4 inst = glm::scale(glm::mat4(1.0f), glm::vec3(side * 1.38f, 1.08f, 1.05f));
			renderer.draw(meshSnitchWingSpar, w1 * inst, matGoldMetal, true);
			renderer.draw(meshSnitchWing,     w1 * inst, matWingIvory, true);
		}
		model = ms.pop();
	}
	model = ms.pop();
}

void QuidditchScene::clean()
{
	for (size_t i = 0; i < staticBatches.size(); i++) {
		staticBatches[i].mesh.cleanData();
	}
	staticBatches.clear();
	staticShadowMesh.cleanData();
	cachedTorchEmbers.clear();
	cachedTorchFlames.clear();
	cachedPavilionGlass.clear();
	cachedTowerFlags.clear();
	cachedTreeCanopies.clear();
	staticBaked = false;

	meshCube.cleanData();
	meshSphere.cleanData();
	meshCylinder.cleanData();
	meshCone.cleanData();
	meshTorus.cleanData();
	meshDisk.cleanData();
	meshTerrain.cleanData();
	meshArch.cleanData();
	meshWallDoorArch.cleanData();
	meshCorridorArch.cleanData();
	meshCorridorFloor.cleanData();
	meshOuterApron.cleanData();
	meshPennant.cleanData();
	meshBroomShaft.cleanData();
	meshBroomTail.cleanData();
	meshHat.cleanData();
	meshCloak.cleanData();
	meshSnitchBody.cleanData();
	meshSnitchWingSpar.cleanData();
	meshSnitchWing.cleanData();
	meshBanner.cleanData();
	meshTreeTrunkA.cleanData();
	meshTreeTrunkB.cleanData();
	meshTreeLeavesA.cleanData();
	meshTreeLeavesB.cleanData();
	meshRock.cleanData();
	meshGrassTuft.cleanData();
	meshHouseFlag.cleanData();
	meshTowerStairChute.cleanData();
	meshTowerOpenMouth.cleanData();
	meshTowerValance.cleanData();
	meshSpireOct.cleanData();
	meshSpireOctA.cleanData();
	meshSpireOctB.cleanData();
	meshSpireQuad.cleanData();
	meshSpireQuadA.cleanData();
	meshSpireQuadB.cleanData();
	meshTorchCup.cleanData();
	meshTorchFlame.cleanData();
	meshTorso.cleanData();
	meshHead.cleanData();
	meshUpperArm.cleanData();
	meshForeSleeve.cleanData();
	meshThigh.cleanData();
	meshShin.cleanData();
	meshBoot.cleanData();
	meshHand.cleanData();
	meshWand.cleanData();
	for (int i = 0; i < 3; i++) meshHeroes[i].cleanData();
	meshSnitchModel.cleanData();
	spellVfx.clean();
	soundEngine.clean();
	texMgr.cleanAll();
}
