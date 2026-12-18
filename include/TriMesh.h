#ifndef _TRI_MESH_H_
#define _TRI_MESH_H_

// =====================================================================
// TriMesh：写实程序化三维网格库
//   - 保留 7 种标准基础几何体（立方体、球体、圆柱、圆锥、圆环、圆盘、平面）
//   - 新增 9 种电影/《霍格沃茨之遗》风格雕塑化曲面网格：
//     1. 起伏苏格兰高地山谷地形高度场（含北侧城堡峭壁与环山谷地）
//     2. 哥特式石砌拱门球员通道
//     3. 光轮 2000 流线弯曲扫帚木柄 & 水滴沟槽尾刷
//     4. 波浪宽檐自然弯折巫师帽 & 竖向垂褶巫师长袍摆
//     5. 羽翼轮廓金色飞贼薄翼 & 垂褶燕尾学院帷幔
//     6. 不规则垂枝苏格兰松树冠层
// =====================================================================

#include "Angel.h"
#include <vector>

struct BoneInfo {
	int parent;
	glm::vec3 restHead;
	glm::vec3 restTail;
};

class TriMesh
{
public:
	TriMesh();
	~TriMesh();

	// ---------- 标准基础几何体 ----------
	void generateCube();
	void generateSphere(int slices, int stacks);
	void generateCylinder(int slices);
	void generateCone(int slices);
	void generateTorus(int majorSeg, int minorSeg, float tubeRadius);
	void generateDisk(int slices);
	void generatePlane(float uvRepeat);

	// ---------- 写实雕塑化程序网格 ----------
	// 苏格兰高地山谷地形（球场内平坦，外围起伏山丘 + 北侧城堡峭壁高台）
	void generateHighlandTerrain(int gridN, float worldSize, float flatA, float flatB);
	// 哥特石砌拱门（中心位于底面中心，通透拱洞沿 Z 轴贯通）
	void generateGothicArch(float width, float height, float depth, float openW, float openH);
	// 光轮 2000 流线弯曲红木扫帚柄（沿 +Z 延伸，带自然微弯与渐变粗细）
	void generateBroomShaft();
	// 光轮 2000 空气动力学水滴型细枝尾刷（带纵向细枝沟槽）
	void generateBroomTail();
	// 写实波浪宽檐自然弯折巫师帽（平滑旋转曲面 + 弯折帽尖）
	void generateWizardHat();
	// 带自然布料竖向垂褶的巫师长袍裙摆/披风
	void generateWizardCloak();
	// 影视 1:1 还原金色飞贼：物理浮雕凹槽球核 + 黄金前缘主翼骨 + 13 羽肋锯齿雕纹镂空薄翼
	void generateSnitchBody();
	void generateSnitchWingSpar();
	void generateSnitchWing();
	// 垂褶燕尾学院长帷幔（XY 平面，挂接点在顶部 y=0，向下延伸至 y=-1）
	void generateClothBanner(int segX, int segY);
	// 不规则垂枝松树冠层（模拟苏格兰高地云杉松枝层次）
	void generatePineBough(int slices, int seedOffset);
	// 立体多叶草丛簇（用于球场围墙根部与门柱周边草坪细节）
	void generateGrassTuft();
	// 双面矩形学院主旗网格（x ∈ [0, 1] 沿旗杆向外飘展，y ∈ [-0.5, 0.5]，UV 精确贴合 3:2 院徽素材）
	void generateHouseFlag(int segX = 16, int segY = 8);
	// 环形通道石板地面椭圆圆环带（按弧长比例无缝分配整数环向 UV）
	void generateEllipticalRing(int segs, float aIn, float bIn, float aOut, float bOut,
								float yHeight, float uTiles, float vTiles);
	// 双面细分布料三角小彩旗（底边 [-0.5, 0.5] 在 y=0, 旗尖在 y=-1, uv.y=0 在挂绳顶沿）
	void generatePennantTriangle();
	// 写实植物与高地岩石：粗粝树干枝桠骨架 / 附着枝梢的交叉松叶羽片簇 / 冰川削面花岗岩
	void generateTreeTrunkBranches(int variant);
	void generateTreeCanopyFronds(int variant);
	void generateHighlandRock();
	// 写实自然人物部件（平滑解剖轮廓、去五官艺术雕塑感、无缝圆润关节）
	void generateWizardTorso();				// 修身宽肩收腰黑袍上身（y ∈ [0, 0.62]）
	void generateCapsuleLimb(float rTop, float rBot, float len); // 带两端球形关节帽的渐变四肢（y ∈ [-len, 0]）
	void generateFlaredSleeve(float rTop, float rCuff, float len); // 霍格沃茨宽松喇叭法袍前袖（y ∈ [-len, 0]）
	void generateSculptedBoot();			// 流线雕琢皮靴（踝部 y=0 向下至鞋底，鞋尖指 +Z）
	void generateSculptedHand();			// 平滑手掌轮廓（腕部 y=0 向下微曲）
	void generateSculptedHead();			// 去五官的柔和雕塑化头颈轮廓（原点位于头心）
	void generateWand();					// 雕刻霍格沃茨魔杖（沿 +Z 延伸，z ∈ [0, 0.44]）
	// 霍格沃茨高塔素材形态组件 & 中世纪锻铁火把网格
	void generateTowerSpireRoof(int sides, bool flared, int parity = -1);	// 棱面收腰尖塔帷幕/板岩顶（支持奇偶条纹分色）
	void generateTowerStairChute();											// 看台前方斜坡通道护栏（对照高塔素材.jpg）
	void generateTowerOpenMouthBox();										// 塔顶标志性 C 型斜开口观赛凉亭（对照高塔素材.jpg）
	void generateTowerValance(int tabsPerSide = 6);							// 塔檐波浪花边垂帘裙边（对照高塔素材.jpg）
	void generateTorchCup();								// 中世纪锻铁郁金香火把篮/火笼（y ∈ [0, 1]）
	void generateTorchFlame();								// 多火舌立体雕塑火焰簇（y ∈ [0, 1], uv.y 为归一高度）

	// 上传顶点数据（使用固定 attribute location：0=pos, 1=normal, 2=uv，多着色器通用）
	void upload();
	void appendTransformed(const TriMesh& src, const glm::mat4& model, const glm::vec2& uvScale);
	bool loadSkinnedMesh(const char* path);
	bool isSkinned() const { return hasSkinning; }
	const std::vector<BoneInfo>& getBones() const { return bones; }
	void draw() const;
	void cleanData();

	int vertexCount() const { return (int)positions.size(); }

	// 供外部查询地形某点高度（放置松树、岩石与城堡时紧贴山坡）
	static float sampleTerrainHeight(float x, float z, float flatA, float flatB);

private:
	void addVertex(const glm::vec3& p, const glm::vec3& n, const glm::vec2& t);
	void addTriangle(const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2,
					 const glm::vec3& n0, const glm::vec3& n1, const glm::vec3& n2,
					 const glm::vec2& t0, const glm::vec2& t1, const glm::vec2& t2);
	void addQuadFlat(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d,
					 float uScale = 1.0f, float vScale = 1.0f);

	std::vector<glm::vec3> positions;
	std::vector<glm::vec3> normals;
	std::vector<glm::vec2> texcoords;
	std::vector<glm::ivec4> boneIds;
	std::vector<glm::vec4>  boneWeights;
	std::vector<unsigned int> indices;
	std::vector<BoneInfo> bones;

	GLuint vao;
	GLuint vbo;
	GLuint ebo;
	int    indexCount;
	bool   hasSkinning;
};

#endif
