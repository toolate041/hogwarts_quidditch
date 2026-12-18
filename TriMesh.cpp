#include "TriMesh.h"
#include <cmath>
#include <fstream>
#include <iostream>

static const glm::vec3 cube_vertices[8] = {
	glm::vec3(-0.5, -0.5, -0.5), glm::vec3(0.5, -0.5, -0.5),
	glm::vec3(-0.5,  0.5, -0.5), glm::vec3(0.5,  0.5, -0.5),
	glm::vec3(-0.5, -0.5,  0.5), glm::vec3(0.5, -0.5,  0.5),
	glm::vec3(-0.5,  0.5,  0.5), glm::vec3(0.5,  0.5,  0.5) };

TriMesh::TriMesh() : vao(0), vbo(0), ebo(0), indexCount(0), hasSkinning(false) {}
TriMesh::~TriMesh() {}

void TriMesh::addVertex(const glm::vec3& p, const glm::vec3& n, const glm::vec2& t)
{
	positions.push_back(p);
	normals.push_back(n);
	texcoords.push_back(t);
}

void TriMesh::addTriangle(const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2,
						  const glm::vec3& n0, const glm::vec3& n1, const glm::vec3& n2,
						  const glm::vec2& t0, const glm::vec2& t1, const glm::vec2& t2)
{
	addVertex(p0, n0, t0);
	addVertex(p1, n1, t1);
	addVertex(p2, n2, t2);
}

void TriMesh::addQuadFlat(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d,
						  float uScale, float vScale)
{
	glm::vec3 n = glm::cross(b - a, c - a);
	float len = glm::length(n);
	n = (len > 1e-6f) ? (n / len) : glm::vec3(0, 1, 0);
	addTriangle(a, b, c, n, n, n, glm::vec2(0, 0), glm::vec2(uScale, 0), glm::vec2(uScale, vScale));
	addTriangle(a, c, d, n, n, n, glm::vec2(0, 0), glm::vec2(uScale, vScale), glm::vec2(0, vScale));
}

// =====================================================================
// 基础几何体
// =====================================================================
void TriMesh::generateCube()
{
	positions.clear(); normals.clear(); texcoords.clear();
	const int faces[6][4] = {
		{4, 5, 7, 6}, {1, 0, 2, 3}, {5, 1, 3, 7},
		{0, 4, 6, 2}, {6, 7, 3, 2}, {0, 1, 5, 4} };
	const glm::vec3 faceNormals[6] = {
		glm::vec3(0, 0, 1), glm::vec3(0, 0, -1), glm::vec3(1, 0, 0),
		glm::vec3(-1, 0, 0), glm::vec3(0, 1, 0), glm::vec3(0, -1, 0) };
	const glm::vec2 uv[4] = { glm::vec2(0, 0), glm::vec2(1, 0), glm::vec2(1, 1), glm::vec2(0, 1) };

	for (int f = 0; f < 6; f++) {
		glm::vec3 n = faceNormals[f];
		const glm::vec3& a = cube_vertices[faces[f][0]];
		const glm::vec3& b = cube_vertices[faces[f][1]];
		const glm::vec3& c = cube_vertices[faces[f][2]];
		const glm::vec3& d = cube_vertices[faces[f][3]];
		addTriangle(a, b, c, n, n, n, uv[0], uv[1], uv[2]);
		addTriangle(a, c, d, n, n, n, uv[0], uv[2], uv[3]);
	}
}

void TriMesh::generateSphere(int slices, int stacks)
{
	positions.clear(); normals.clear(); texcoords.clear();
	for (int i = 0; i < stacks; i++) {
		float v0 = (float)i / stacks, v1 = (float)(i + 1) / stacks;
		float phi0 = (float)M_PI * (v0 - 0.5f), phi1 = (float)M_PI * (v1 - 0.5f);
		for (int j = 0; j < slices; j++) {
			float u0 = (float)j / slices, u1 = (float)(j + 1) / slices;
			float th0 = 2.0f * (float)M_PI * u0, th1 = 2.0f * (float)M_PI * u1;
			glm::vec3 p00(cos(phi0) * cos(th0), sin(phi0), -cos(phi0) * sin(th0));
			glm::vec3 p10(cos(phi0) * cos(th1), sin(phi0), -cos(phi0) * sin(th1));
			glm::vec3 p01(cos(phi1) * cos(th0), sin(phi1), -cos(phi1) * sin(th0));
			glm::vec3 p11(cos(phi1) * cos(th1), sin(phi1), -cos(phi1) * sin(th1));
			addTriangle(p00, p10, p11, p00, p10, p11,
						glm::vec2(u0, v0), glm::vec2(u1, v0), glm::vec2(u1, v1));
			addTriangle(p00, p11, p01, p00, p11, p01,
						glm::vec2(u0, v0), glm::vec2(u1, v1), glm::vec2(u0, v1));
		}
	}
}

void TriMesh::generateCylinder(int slices)
{
	positions.clear(); normals.clear(); texcoords.clear();
	for (int j = 0; j < slices; j++) {
		float u0 = (float)j / slices, u1 = (float)(j + 1) / slices;
		float a0 = 2.0f * (float)M_PI * u0, a1 = 2.0f * (float)M_PI * u1;
		glm::vec3 n0(cos(a0), 0, -sin(a0)), n1(cos(a1), 0, -sin(a1));
		glm::vec3 b0 = n0 + glm::vec3(0, -0.5f, 0), b1 = n1 + glm::vec3(0, -0.5f, 0);
		glm::vec3 t0 = n0 + glm::vec3(0, 0.5f, 0), t1 = n1 + glm::vec3(0, 0.5f, 0);
		addTriangle(b0, b1, t1, n0, n1, n1, glm::vec2(u0, 0), glm::vec2(u1, 0), glm::vec2(u1, 1));
		addTriangle(b0, t1, t0, n0, n1, n0, glm::vec2(u0, 0), glm::vec2(u1, 1), glm::vec2(u0, 1));
		glm::vec3 up(0, 1, 0), down(0, -1, 0);
		addTriangle(glm::vec3(0, 0.5f, 0), t0, t1, up, up, up,
					glm::vec2(0.5f, 0.5f), glm::vec2(0.5f + 0.5f * n0.x, 0.5f - 0.5f * n0.z),
					glm::vec2(0.5f + 0.5f * n1.x, 0.5f - 0.5f * n1.z));
		addTriangle(glm::vec3(0, -0.5f, 0), b1, b0, down, down, down,
					glm::vec2(0.5f, 0.5f), glm::vec2(0.5f + 0.5f * n1.x, 0.5f - 0.5f * n1.z),
					glm::vec2(0.5f + 0.5f * n0.x, 0.5f - 0.5f * n0.z));
	}
}

void TriMesh::generateCone(int slices)
{
	positions.clear(); normals.clear(); texcoords.clear();
	glm::vec3 apex(0, 1, 0);
	for (int j = 0; j < slices; j++) {
		float u0 = (float)j / slices, u1 = (float)(j + 1) / slices;
		float a0 = 2.0f * (float)M_PI * u0, a1 = 2.0f * (float)M_PI * u1;
		glm::vec3 p0(cos(a0), 0, -sin(a0)), p1(cos(a1), 0, -sin(a1));
		glm::vec3 n0 = glm::normalize(glm::vec3(cos(a0), 1.0f, -sin(a0)));
		glm::vec3 n1 = glm::normalize(glm::vec3(cos(a1), 1.0f, -sin(a1)));
		glm::vec3 na = glm::normalize(n0 + n1);
		addTriangle(p0, p1, apex, n0, n1, na, glm::vec2(u0, 0), glm::vec2(u1, 0), glm::vec2((u0 + u1) * 0.5f, 1));
		glm::vec3 down(0, -1, 0);
		addTriangle(glm::vec3(0), p1, p0, down, down, down,
					glm::vec2(0.5f, 0.5f), glm::vec2(0.5f + 0.5f * p1.x, 0.5f - 0.5f * p1.z),
					glm::vec2(0.5f + 0.5f * p0.x, 0.5f - 0.5f * p0.z));
	}
}

void TriMesh::generateTorus(int majorSeg, int minorSeg, float r)
{
	positions.clear(); normals.clear(); texcoords.clear();
	for (int i = 0; i < majorSeg; i++) {
		for (int j = 0; j < minorSeg; j++) {
			float us[2] = { (float)i / majorSeg, (float)(i + 1) / majorSeg };
			float vs[2] = { (float)j / minorSeg, (float)(j + 1) / minorSeg };
			glm::vec3 P[2][2], N[2][2];
			for (int a = 0; a < 2; a++)
				for (int b = 0; b < 2; b++) {
					float u = us[a] * 2.0f * (float)M_PI, v = vs[b] * 2.0f * (float)M_PI;
					glm::vec3 center(cos(u), sin(u), 0);
					N[a][b] = glm::vec3(cos(v) * cos(u), cos(v) * sin(u), sin(v));
					P[a][b] = center + r * N[a][b];
				}
			addTriangle(P[0][0], P[1][0], P[1][1], N[0][0], N[1][0], N[1][1],
						glm::vec2(us[0], vs[0]), glm::vec2(us[1], vs[0]), glm::vec2(us[1], vs[1]));
			addTriangle(P[0][0], P[1][1], P[0][1], N[0][0], N[1][1], N[0][1],
						glm::vec2(us[0], vs[0]), glm::vec2(us[1], vs[1]), glm::vec2(us[0], vs[1]));
		}
	}
}

void TriMesh::generateDisk(int slices)
{
	positions.clear(); normals.clear(); texcoords.clear();
	glm::vec3 up(0, 1, 0);
	for (int j = 0; j < slices; j++) {
		float a0 = 2.0f * (float)M_PI * j / slices, a1 = 2.0f * (float)M_PI * (j + 1) / slices;
		glm::vec3 p0(cos(a0), 0, -sin(a0)), p1(cos(a1), 0, -sin(a1));
		addTriangle(glm::vec3(0), p0, p1, up, up, up,
					glm::vec2(0.5f, 0.5f),
					glm::vec2(0.5f + 0.5f * p0.x, 0.5f - 0.5f * p0.z),
					glm::vec2(0.5f + 0.5f * p1.x, 0.5f - 0.5f * p1.z));
	}
}

void TriMesh::generatePlane(float uvRepeat)
{
	positions.clear(); normals.clear(); texcoords.clear();
	glm::vec3 up(0, 1, 0);
	glm::vec3 a(-0.5f, 0, 0.5f), b(0.5f, 0, 0.5f), c(0.5f, 0, -0.5f), d(-0.5f, 0, -0.5f);
	addTriangle(a, b, c, up, up, up, glm::vec2(0, 0), glm::vec2(uvRepeat, 0), glm::vec2(uvRepeat, uvRepeat));
	addTriangle(a, c, d, up, up, up, glm::vec2(0, 0), glm::vec2(uvRepeat, uvRepeat), glm::vec2(0, uvRepeat));
}

// =====================================================================
// 写实雕塑化网格 1：苏格兰高地山谷地形高度场（球场坐落于群山谷地之中）
// =====================================================================
static float smoothstepf(float e0, float e1, float x)
{
	float t = glm::clamp((x - e0) / (e1 - e0), 0.0f, 1.0f);
	return t * t * (3.0f - 2.0f * t);
}

float TriMesh::sampleTerrainHeight(float x, float z, float flatA, float flatB)
{
	// 椭圆归一化半径：球场与高塔看台所在谷底保持平坦
	float rx = x / flatA, rz = z / flatB;
	float r = sqrt(rx * rx + rz * rz);
	float bowlMask = smoothstepf(1.02f, 1.75f, r);
	if (bowlMask <= 0.0001f) return -0.02f;

	// 多频山脊起伏（模拟苏格兰高地连绵山峦）
	float ridge1 = sin(x * 0.032f + 0.7f) * cos(z * 0.028f - 0.4f);
	float ridge2 = sin(x * 0.071f - z * 0.054f) * 0.5f;
	float ridge3 = cos(x * 0.13f + z * 0.11f) * 0.22f;
	float hills = (ridge1 * 0.55f + 0.55f + ridge2 * 0.35f + ridge3 * 0.25f) * 16.0f;

	// 外围环山抬升
	float rimLift = smoothstepf(1.35f, 3.2f, r) * 26.0f;

	// 北侧 (-Z) 霍格沃茨城堡峭壁高台（与城堡位置 z ≈ -175 对齐，巍然俯瞰黑湖）
	float dxC = (x - 0.0f) / 68.0f;
	float dzC = (z + 180.0f) / 34.0f;
	float castleCliff = expf(-(dxC * dxC + dzC * dzC)) * 28.0f;

	// 城堡峭壁正前方苏格兰黑湖谷地洼盆（x ∈ [-130, +55], z ∈ [-158, -94]，平滑下陷形成湖岸线）
	float dxL = (x + 28.0f) / 86.0f;
	float dzL = (z + 124.0f) / 30.0f;
	float lakeBowl = expf(-(dxL * dxL + dzL * dzL));

	float h = -0.02f + bowlMask * (hills + rimLift + castleCliff);
	// 湖盆区自然压低至水面 (-1.6m) 以下，保留岸边微斜坡过渡
	h = glm::mix(h, -4.8f, smoothstepf(0.18f, 0.85f, lakeBowl));
	return h;
}

void TriMesh::generateHighlandTerrain(int gridN, float worldSize, float flatA, float flatB)
{
	positions.clear(); normals.clear(); texcoords.clear();
	float half = worldSize * 0.5f;
	float step = worldSize / (float)gridN;
	float uvTile = 26.0f;

	auto getPos = [&](int ix, int iz) -> glm::vec3 {
		float x = -half + ix * step;
		float z = -half + iz * step;
		return glm::vec3(x, sampleTerrainHeight(x, z, flatA, flatB), z);
	};
	auto getNorm = [&](float x, float z) -> glm::vec3 {
		float eps = 0.8f;
		float hL = sampleTerrainHeight(x - eps, z, flatA, flatB);
		float hR = sampleTerrainHeight(x + eps, z, flatA, flatB);
		float hD = sampleTerrainHeight(x, z - eps, flatA, flatB);
		float hU = sampleTerrainHeight(x, z + eps, flatA, flatB);
		return glm::normalize(glm::vec3(hL - hR, 2.0f * eps, hD - hU));
	};

	for (int iz = 0; iz < gridN; iz++) {
		for (int ix = 0; ix < gridN; ix++) {
			// 在下沉环形深沟区（椭圆形外沿内侧）掏空地形网格，由深沟底面与外圈草坪裙边无缝衔接
			float cx = -half + (ix + 0.5f) * step;
			float cz = -half + (iz + 0.5f) * step;
			float rx = cx / 81.5f, rz = cz / 53.5f;
			if (rx * rx + rz * rz < 1.0f) continue;

			glm::vec3 p00 = getPos(ix,     iz);
			glm::vec3 p10 = getPos(ix + 1, iz);
			glm::vec3 p01 = getPos(ix,     iz + 1);
			glm::vec3 p11 = getPos(ix + 1, iz + 1);
			glm::vec3 n00 = getNorm(p00.x, p00.z), n10 = getNorm(p10.x, p10.z);
			glm::vec3 n01 = getNorm(p01.x, p01.z), n11 = getNorm(p11.x, p11.z);
			glm::vec2 t00((float)ix / gridN * uvTile,       (float)iz / gridN * uvTile);
			glm::vec2 t10((float)(ix + 1) / gridN * uvTile, (float)iz / gridN * uvTile);
			glm::vec2 t01((float)ix / gridN * uvTile,       (float)(iz + 1) / gridN * uvTile);
			glm::vec2 t11((float)(ix + 1) / gridN * uvTile, (float)(iz + 1) / gridN * uvTile);

			addTriangle(p00, p01, p11, n00, n01, n11, t00, t01, t11);
			addTriangle(p00, p11, p10, n00, n11, n10, t00, t11, t10);
		}
	}
}

// =====================================================================
// 写实雕塑化网格 2：哥特尖顶石砌拱门球员通道（沿 Z 轴贯通）
// =====================================================================
void TriMesh::generateGothicArch(float width, float height, float depth, float openW, float openH)
{
	positions.clear(); normals.clear(); texcoords.clear();
	float hw = width * 0.5f, hd = depth * 0.5f, ow = openW * 0.5f;
	float springY = openH * 0.62f;		// 拱券起拱高度
	float archRise = openH - springY;
	int segs = 12;

	// 左右石墩
	for (int s = -1; s <= 1; s += 2) {
		float xIn = s * ow, xOut = s * hw;
		float x0 = (s < 0) ? xOut : xIn;
		float x1 = (s < 0) ? xIn  : xOut;
		addQuadFlat(glm::vec3(x0, 0, hd),  glm::vec3(x1, 0, hd),  glm::vec3(x1, springY, hd),  glm::vec3(x0, springY, hd), 0.7f, 1.2f);
		addQuadFlat(glm::vec3(x1, 0, -hd), glm::vec3(x0, 0, -hd), glm::vec3(x0, springY, -hd), glm::vec3(x1, springY, -hd), 0.7f, 1.2f);
		addQuadFlat(glm::vec3(xIn, 0, (s > 0 ? -hd : hd)), glm::vec3(xIn, 0, (s > 0 ? hd : -hd)),
					glm::vec3(xIn, springY, (s > 0 ? hd : -hd)), glm::vec3(xIn, springY, (s > 0 ? -hd : hd)), 1.0f, 1.2f);
		addQuadFlat(glm::vec3(xOut, 0, (s > 0 ? hd : -hd)), glm::vec3(xOut, 0, (s > 0 ? -hd : hd)),
					glm::vec3(xOut, height, (s > 0 ? -hd : hd)), glm::vec3(xOut, height, (s > 0 ? hd : -hd)), 1.0f, 2.0f);
	}

	// 顶部尖拱壁与内拱顶（哥特微尖拱曲线）
	auto archPt = [&](int i) -> glm::vec2 {
		float t = (float)i / segs;			// 0(右) -> 1(左)
		float a = t * (float)M_PI;
		float ax = cos(a) * ow;
		// 略带哥特尖顶感：sin(a)^0.82
		float s = sin(a);
		float ay = springY + pow(s > 0.0f ? s : 0.0f, 0.82f) * archRise;
		return glm::vec2(ax, ay);
	};

	for (int i = 0; i < segs; i++) {
		glm::vec2 p0 = archPt(i), p1 = archPt(i + 1);
		float topX0 = (i == 0) ? hw : p0.x;
		float topX1 = (i == segs - 1) ? -hw : p1.x;
		// 前后拱肩墙面
		addQuadFlat(glm::vec3(p1.x, p1.y, hd), glm::vec3(p0.x, p0.y, hd),
					glm::vec3(topX0, height, hd), glm::vec3(topX1, height, hd), 0.4f, 0.6f);
		addQuadFlat(glm::vec3(p0.x, p0.y, -hd), glm::vec3(p1.x, p1.y, -hd),
					glm::vec3(topX1, height, -hd), glm::vec3(topX0, height, -hd), 0.4f, 0.6f);
		// 内拱券顶面
		addQuadFlat(glm::vec3(p0.x, p0.y, -hd), glm::vec3(p0.x, p0.y, hd),
					glm::vec3(p1.x, p1.y, hd), glm::vec3(p1.x, p1.y, -hd), 0.4f, 1.0f);
	}
	// 顶部压顶石平台
	addQuadFlat(glm::vec3(-hw, height, hd), glm::vec3(hw, height, hd),
				glm::vec3(hw, height, -hd), glm::vec3(-hw, height, -hd), 2.0f, 1.0f);
}

// =====================================================================
// 写实雕塑化网格 3：电影 1:1 光轮 2000 流线曲线桃花心木扫帚柄（沿 +Z 延伸）
//   - 真实影视轮廓：前端优雅流线微弧收尖、握柄段饱满椭圆形截面、座部自然贴合凹弧、尾部微扬接入铜箍
//   - 解析有限差分法线 + 前后端圆润封口，呈现抛光桃花心木镜面高光流动感
// =====================================================================
void TriMesh::generateBroomShaft()
{
	positions.clear(); normals.clear(); texcoords.clear();
	const int rings = 38, slices = 24;

	auto spineY = [&](float t) -> float {
		// t ∈ [0, 1] 对应 z ∈ [-0.88, +1.48]
		// 尾部微抬 -> 坐鞍处自然低凹 -> 前握柄处流畅上拱 -> 鼻端略微柔缓收平
		float saddleDip = -0.036f * expf(-powf((t - 0.36f) / 0.22f, 2.0f));
		float frontArch =  0.078f * expf(-powf((t - 0.76f) / 0.28f, 2.0f));
		float noseDrop  = -0.022f * powf(glm::max(0.0f, t - 0.78f) / 0.22f, 2.0f);
		float tailLift  =  0.026f * powf(glm::max(0.0f, 0.28f - t) / 0.28f, 1.8f);
		return saddleDip + frontArch + noseDrop + tailLift;
	};
	auto spineZ = [&](float t) -> float {
		return -0.88f + t * 2.36f;
	};
	auto sectionRadii = [&](float t, float& outRx, float& outRy) {
		// 光轮 2000 截面并非单调圆管：握柄与座部略呈竖椭圆（rx < ry），尾端收细进束箍，前端流线收圆鼻
		float baseR = 0.041f;
		float gripSwell = 1.0f + 0.22f * expf(-powf((t - 0.56f) / 0.24f, 2.0f));
		float tailSlim  = 1.0f - 0.16f * smoothstepf(0.22f, 0.0f, t);
		float frontTaper = 1.0f - 0.36f * smoothstepf(0.72f, 0.96f, t);
		float tipCap = (t > 0.95f) ? sqrtf(glm::max(0.04f, 1.0f - powf((t - 0.95f) / 0.05f, 2.0f))) : 1.0f;
		float r = baseR * gripSwell * tailSlim * frontTaper * tipCap;
		float oval = 1.0f + 0.14f * sinf(t * (float)M_PI);
		outRx = r * (1.0f / sqrtf(oval));
		outRy = r * sqrtf(oval);
	};

	auto shaftPt = [&](float t, float a) -> glm::vec3 {
		float rx, ry;
		sectionRadii(t, rx, ry);
		float yC = spineY(t), zC = spineZ(t);
		// 根据局部切线倾角让截面略微垂直于中轴线
		float dy = spineY(glm::min(1.0f, t + 0.01f)) - spineY(glm::max(0.0f, t - 0.01f));
		float dz = spineZ(glm::min(1.0f, t + 0.01f)) - spineZ(glm::max(0.0f, t - 0.01f));
		float len = sqrtf(dy * dy + dz * dz);
		glm::vec3 tang(0.0f, dy / len, dz / len);
		glm::vec3 up = glm::normalize(glm::vec3(0.0f, tang.z, -tang.y));
		glm::vec3 right(1.0f, 0.0f, 0.0f);
		return glm::vec3(0.0f, yC, zC) + right * (rx * cosf(a)) + up * (ry * sinf(a));
	};

	for (int i = 0; i < rings; i++) {
		float t0 = (float)i / rings, t1 = (float)(i + 1) / rings;
		for (int j = 0; j < slices; j++) {
			float u0 = (float)j / slices, u1 = (float)(j + 1) / slices;
			float a0 = 2.0f * (float)M_PI * u0, a1 = 2.0f * (float)M_PI * u1;
			glm::vec3 p00 = shaftPt(t0, a0), p10 = shaftPt(t0, a1);
			glm::vec3 p01 = shaftPt(t1, a0), p11 = shaftPt(t1, a1);
			auto calcN = [&](float t, float a) {
				glm::vec3 dt = shaftPt(glm::min(t + 0.012f, 0.999f), a) - shaftPt(glm::max(t - 0.012f, 0.001f), a);
				glm::vec3 da = shaftPt(t, a + 0.03f) - shaftPt(t, a - 0.03f);
				glm::vec3 n = glm::cross(da, dt);
				return (glm::length(n) > 1e-6f) ? glm::normalize(n) : glm::vec3(0, 1, 0);
			};
			glm::vec3 n00 = calcN(t0, a0), n10 = calcN(t0, a1);
			glm::vec3 n01 = calcN(t1, a0), n11 = calcN(t1, a1);
			addTriangle(p00, p01, p11, n00, n01, n11, glm::vec2(u0, t0 * 3.5f), glm::vec2(u0, t1 * 3.5f), glm::vec2(u1, t1 * 3.5f));
			addTriangle(p00, p11, p10, n00, n11, n10, glm::vec2(u0, t0 * 3.5f), glm::vec2(u1, t1 * 3.5f), glm::vec2(u1, t0 * 3.5f));
		}
	}
	// 前端圆润木鼻封口
	glm::vec3 tipCenter(0.0f, spineY(1.0f), spineZ(1.0f) + 0.012f);
	glm::vec3 tipN(0.0f, 0.0f, 1.0f);
	for (int j = 0; j < slices; j++) {
		float a0 = 2.0f * (float)M_PI * j / slices;
		float a1 = 2.0f * (float)M_PI * (j + 1) / slices;
		addTriangle(shaftPt(1.0f, a0), tipCenter, shaftPt(1.0f, a1), tipN, tipN, tipN,
					glm::vec2(0.5f, 1.0f), glm::vec2(0.5f, 1.0f), glm::vec2(0.5f, 1.0f));
	}
}

// =====================================================================
// 写实雕塑化网格 4：光轮 2000 多层次斜切天然桦木细枝尾刷
//   - 内层：紧凑流线水滴形细枝主束（32 道深沟槽 + 尾部电影招牌斜切轮廓）
//   - 外层：28 根独立微翘天然桦木细枝梢，打破机械光滑轮廓，真实还原捆扎枝束质感！
// =====================================================================
void TriMesh::generateBroomTail()
{
	positions.clear(); normals.clear(); texcoords.clear();
	const int rings = 24, slices = 44;

	auto tailPt = [&](float t, float a) -> glm::vec3 {
		// 尾部斜切长度：下缘比上缘略向后延展，呈空气动力学斜掠轮廓
		float lenAtA = 1.04f - 0.13f * sinf(a);
		float z = -t * lenAtA;
		// 束环后迅速舒展为流线水滴体，后半段利落收束
		float env = 0.048f + 0.172f * sinf(powf(t, 0.68f) * (float)M_PI * 0.90f);
		if (t > 0.78f) env *= (1.0f - 0.42f * smoothstepf(0.78f, 1.0f, t));
		// 32 道清晰纵向桦木枝沟槽 + 次级天然不规则起伏
		float groove = 1.0f + (0.075f * sinf(a * 28.0f) + 0.038f * cosf(a * 17.0f + t * 2.2f))
					 * smoothstepf(0.06f, 0.35f, t);
		float rx = env * groove * 0.92f;
		float ry = env * groove * 1.08f;
		// 尾束略微随重心自然垂落微弧
		float drop = -0.055f * t * t;
		return glm::vec3(rx * cosf(a), drop + ry * sinf(a), z);
	};

	for (int i = 0; i < rings; i++) {
		float t0 = (float)i / rings, t1 = (float)(i + 1) / rings;
		for (int j = 0; j < slices; j++) {
			float u0 = (float)j / slices, u1 = (float)(j + 1) / slices;
			float a0 = 2.0f * (float)M_PI * u0, a1 = 2.0f * (float)M_PI * u1;
			glm::vec3 p00 = tailPt(t0, a0), p10 = tailPt(t0, a1);
			glm::vec3 p01 = tailPt(t1, a0), p11 = tailPt(t1, a1);
			auto calcN = [&](float t, float a) {
				glm::vec3 dt = tailPt(glm::min(t + 0.015f, 0.999f), a) - tailPt(glm::max(t - 0.015f, 0.001f), a);
				glm::vec3 da = tailPt(t, a + 0.025f) - tailPt(t, a - 0.025f);
				glm::vec3 n = glm::cross(dt, da);
				return (glm::length(n) > 1e-6f) ? glm::normalize(n) : glm::vec3(0, 1, 0);
			};
			glm::vec3 n00 = calcN(t0, a0), n10 = calcN(t0, a1);
			glm::vec3 n01 = calcN(t1, a0), n11 = calcN(t1, a1);
			addTriangle(p00, p10, p11, n00, n10, n11, glm::vec2(u0 * 3.0f, t0 * 2.0f), glm::vec2(u1 * 3.0f, t0 * 2.0f), glm::vec2(u1 * 3.0f, t1 * 2.0f));
			addTriangle(p00, p11, p01, n00, n11, n01, glm::vec2(u0 * 3.0f, t0 * 2.0f), glm::vec2(u1 * 3.0f, t1 * 2.0f), glm::vec2(u0 * 3.0f, t1 * 2.0f));
		}
	}

	// 斜切尾端封口（深暗切面，避免从后方看进空心尾刷）
	glm::vec3 backC(0.0f, -0.055f, -0.96f);
	glm::vec3 backN(0.0f, 0.14f, -0.99f);
	for (int j = 0; j < slices; j++) {
		float a0 = 2.0f * (float)M_PI * j / slices;
		float a1 = 2.0f * (float)M_PI * (j + 1) / slices;
		addTriangle(tailPt(1.0f, a0), tailPt(1.0f, a1), backC, backN, backN, backN,
					glm::vec2(0.5f, 0.5f), glm::vec2(0.5f, 0.5f), glm::vec2(0.5f, 0.5f));
	}

	// 外层 28 根独立自然微散桦木细枝梢（四棱细条，从铜箍下方顺流线贴合外展并自然收尖）
	const int numSprigs = 28;
	const int sprigSegs = 6;
	for (int s = 0; s < numSprigs; s++) {
		float a = (2.0f * (float)M_PI * s) / numSprigs + 0.11f * sinf(s * 3.7f);
		float lenScale = 0.86f + 0.24f * (0.5f + 0.5f * sinf(s * 5.3f + 0.7f));
		float splayOut = 0.016f + 0.022f * (0.5f + 0.5f * cosf(s * 4.1f));
		float twistA   = 0.10f * sinf(s * 2.9f);
		glm::vec3 radDir(cosf(a), sinf(a), 0.0f);
		glm::vec3 sideDir(-sinf(a), cosf(a), 0.0f);

		auto sprigCenter = [&](float u) -> glm::vec3 {
			float t = glm::clamp(u * lenScale, 0.0f, 1.0f);
			glm::vec3 base = tailPt(t, a + twistA * u);
			float lift = splayOut * powf(u, 1.55f);
			float tailExtra = (u * lenScale > 1.0f) ? (u * lenScale - 1.0f) * -0.95f : 0.0f;
			return base + radDir * lift + glm::vec3(0.0f, -0.015f * u * u, tailExtra);
		};

		for (int k = 0; k < sprigSegs; k++) {
			float u0 = (float)k / sprigSegs, u1 = (float)(k + 1) / sprigSegs;
			glm::vec3 c0 = sprigCenter(u0), c1 = sprigCenter(u1);
			float w0 = glm::mix(0.0085f, 0.0018f, u0);
			float w1 = glm::mix(0.0085f, 0.0012f, u1);
			for (int f = 0; f < 4; f++) {
				float fa0 = f * (float)M_PI * 0.5f;
				float fa1 = (f + 1) * (float)M_PI * 0.5f;
				glm::vec3 d0 = radDir * cosf(fa0) + sideDir * sinf(fa0);
				glm::vec3 d1 = radDir * cosf(fa1) + sideDir * sinf(fa1);
				glm::vec3 p00 = c0 + d0 * w0, p10 = c0 + d1 * w0;
				glm::vec3 p01 = c1 + d0 * w1, p11 = c1 + d1 * w1;
				glm::vec3 n = glm::normalize(d0 + d1);
				addTriangle(p00, p10, p11, n, n, n, glm::vec2(0.0f, u0), glm::vec2(1.0f, u0), glm::vec2(1.0f, u1));
				addTriangle(p00, p11, p01, n, n, n, glm::vec2(0.0f, u0), glm::vec2(1.0f, u1), glm::vec2(0.0f, u1));
			}
		}
	}
}

// =====================================================================
// 写实雕塑化网格 5：自然波浪宽檐弯尖巫师帽（一体平滑曲面）
// =====================================================================
void TriMesh::generateWizardHat()
{
	positions.clear(); normals.clear(); texcoords.clear();
	const int rings = 22, slices = 28;

	// 参数 t ∈ [0, 1]：0..0.30 为自然下垂波浪宽帽檐，0.30..1.0 为向后弯折的尖顶帽身
	auto hatPt = [&](float t, float a) -> glm::vec3 {
		float r, y, bendZ = 0.0f, bendX = 0.0f;
		if (t < 0.30f) {
			float k = t / 0.30f;			// 0 外檐 -> 1 帽冠底
			r = glm::mix(0.45f, 0.185f, k);
			// 有机波浪起伏帽檐（前后略垂、两侧微翘）
			float wave = (1.0f - k) * (0.032f * cos(2.0f * a) - 0.024f * sin(a) - 0.035f);
			y = wave + k * 0.02f;
		}
		else {
			float k = (t - 0.30f) / 0.70f;	// 0 帽冠底 -> 1 弯尖顶
			r = 0.185f * pow(1.0f - k, 1.15f);
			// 帽身略带皮质折痕与向后右侧自然垂弯
			float crinkle = 1.0f + 0.045f * sin(k * 16.0f + a * 2.0f) * (1.0f - k);
			r *= crinkle;
			y = 0.02f + 0.58f * sin(k * (float)M_PI * 0.56f);
			bendZ = -0.34f * k * k * k;
			bendX =  0.08f * k * k;
		}
		return glm::vec3(bendX + r * cos(a), y, bendZ - r * sin(a));
	};

	for (int i = 0; i < rings; i++) {
		float t0 = (float)i / rings, t1 = (float)(i + 1) / rings;
		for (int j = 0; j < slices; j++) {
			float u0 = (float)j / slices, u1 = (float)(j + 1) / slices;
			float a0 = 2.0f * (float)M_PI * u0, a1 = 2.0f * (float)M_PI * u1;
			glm::vec3 p00 = hatPt(t0, a0), p10 = hatPt(t0, a1);
			glm::vec3 p01 = hatPt(t1, a0), p11 = hatPt(t1, a1);
			auto calcN = [&](float t, float a) {
				glm::vec3 pt = hatPt(glm::min(t + 0.01f, 0.999f), a) - hatPt(glm::max(t - 0.01f, 0.0f), a);
				glm::vec3 pa = hatPt(t, a + 0.02f) - hatPt(t, a - 0.02f);
				glm::vec3 n = glm::cross(pa, pt);
				return (glm::length(n) > 1e-6f) ? glm::normalize(n) : glm::vec3(0, 1, 0);
			};
			glm::vec3 n00 = calcN(t0, a0), n10 = calcN(t0, a1);
			glm::vec3 n01 = calcN(t1, a0), n11 = calcN(t1, a1);
			addTriangle(p00, p10, p11, n00, n10, n11, glm::vec2(u0 * 2.0f, t0 * 2.0f), glm::vec2(u1 * 2.0f, t0 * 2.0f), glm::vec2(u1 * 2.0f, t1 * 2.0f));
			addTriangle(p00, p11, p01, n00, n11, n01, glm::vec2(u0 * 2.0f, t0 * 2.0f), glm::vec2(u1 * 2.0f, t1 * 2.0f), glm::vec2(u0 * 2.0f, t1 * 2.0f));
		}
	}
}

// =====================================================================
// 写实雕塑化网格 6：霍格沃茨对襟开叉修身巫师长袍下摆（y ∈ [0, 1]）
//   - 正面 (+Z) 自然对襟开口露出深色长裤与迈步双腿，告别裙子廓形
//   - 双面有厚度剪裁（外层+内衬+前襟边缘封口），任意视角均无透空穿帮
// =====================================================================
void TriMesh::generateWizardCloak()
{
	positions.clear(); normals.clear(); texcoords.clear();
	const int rings = 14, slices = 24;
	const float thick = 0.014f;

	// 计算长袍曲面点（layer = +1 外表面，layer = -1 内衬面）
	// 参数 u ∈ [0, 1] 沿后背与两侧扫过，正前方 (+Z, a = -PI/2) 留出自然对襟开口
	auto pt = [&](float t, float u, float layer) -> glm::vec3 {
		float openHalf = glm::mix(0.56f, 0.24f, pow(t, 0.85f));
		float aMin = -(float)M_PI * 0.5f + openHalf;
		float aMax =  (float)M_PI * 1.5f - openHalf;
		float a = glm::mix(aMin, aMax, u);

		// 修身垂坠长袍轮廓（直筒微舒展，绝非大摆裙）
		float rxBase = glm::mix(0.245f, 0.198f, pow(t, 0.90f));
		float rzBase = glm::mix(0.205f, 0.158f, pow(t, 0.90f));
		// 柔和垂褶（仅保留自然羊毛衣褶起伏）
		float edgeFade = sinf(u * (float)M_PI);
		float fold = 1.0f + 0.038f * (1.0f - t) * edgeFade * sinf(u * 16.0f);
		float rx = rxBase * fold + layer * (thick * 0.5f);
		float rz = rzBase * fold + layer * (thick * 0.5f);
		// 后摆微微顺重力向后自然垂落
		float backTrail = -0.042f * (1.0f - t) * glm::max(0.0f, sinf(a));
		return glm::vec3(rx * cosf(a), t, -rz * sinf(a) + backTrail);
	};

	auto emitSide = [&](float layer) {
		for (int i = 0; i < rings; i++) {
			float t0 = (float)i / rings, t1 = (float)(i + 1) / rings;
			for (int j = 0; j < slices; j++) {
				float u0 = (float)j / slices, u1 = (float)(j + 1) / slices;
				glm::vec3 p00 = pt(t0, u0, layer), p10 = pt(t0, u1, layer);
				glm::vec3 p01 = pt(t1, u0, layer), p11 = pt(t1, u1, layer);
				auto calcN = [&](float t, float u) {
					glm::vec3 dt = pt(glm::min(t + 0.02f, 1.0f), u, layer) - pt(glm::max(t - 0.02f, 0.0f), u, layer);
					glm::vec3 du = pt(t, glm::min(u + 0.02f, 1.0f), layer) - pt(t, glm::max(u - 0.02f, 0.0f), layer);
					glm::vec3 n = glm::cross(du, dt) * layer;
					return (glm::length(n) > 1e-6f) ? glm::normalize(n) : glm::vec3(0, 0, -layer);
				};
				glm::vec3 n00 = calcN(t0, u0), n10 = calcN(t0, u1);
				glm::vec3 n01 = calcN(t1, u0), n11 = calcN(t1, u1);
				if (layer > 0.0f) {
					addTriangle(p00, p10, p11, n00, n10, n11, glm::vec2(u0 * 1.8f, t0 * 2.0f), glm::vec2(u1 * 1.8f, t0 * 2.0f), glm::vec2(u1 * 1.8f, t1 * 2.0f));
					addTriangle(p00, p11, p01, n00, n11, n01, glm::vec2(u0 * 1.8f, t0 * 2.0f), glm::vec2(u1 * 1.8f, t1 * 2.0f), glm::vec2(u0 * 1.8f, t1 * 2.0f));
				}
				else {
					addTriangle(p00, p11, p10, n00, n11, n10, glm::vec2(u0 * 1.8f, t0 * 2.0f), glm::vec2(u1 * 1.8f, t1 * 2.0f), glm::vec2(u1 * 1.8f, t0 * 2.0f));
					addTriangle(p00, p01, p11, n00, n01, n11, glm::vec2(u0 * 1.8f, t0 * 2.0f), glm::vec2(u0 * 1.8f, t1 * 2.0f), glm::vec2(u1 * 1.8f, t1 * 2.0f));
				}
			}
		}
	};

	emitSide(+1.0f);
	emitSide(-1.0f);

	// 封合左右对襟前边缘与底边厚度，呈现厚实羊毛长袍质感
	for (int i = 0; i < rings; i++) {
		float t0 = (float)i / rings, t1 = (float)(i + 1) / rings;
		// 左侧前襟 (u = 0)
		addQuadFlat(pt(t0, 0.0f, -1.0f), pt(t0, 0.0f, +1.0f), pt(t1, 0.0f, +1.0f), pt(t1, 0.0f, -1.0f), 0.1f, 0.5f);
		// 右侧前襟 (u = 1)
		addQuadFlat(pt(t0, 1.0f, +1.0f), pt(t0, 1.0f, -1.0f), pt(t1, 1.0f, -1.0f), pt(t1, 1.0f, +1.0f), 0.1f, 0.5f);
	}
	for (int j = 0; j < slices; j++) {
		float u0 = (float)j / slices, u1 = (float)(j + 1) / slices;
		addQuadFlat(pt(0.0f, u0, -1.0f), pt(0.0f, u1, -1.0f), pt(0.0f, u1, +1.0f), pt(0.0f, u0, +1.0f), 0.2f, 0.1f);
	}
}

// =====================================================================
// 影视 1:1 还原金色飞贼 7A：物理浮雕凹槽黄金球核（72x48 高密网格）
//   - 与 2048x1024 snitch_gold.png 使用 100% 一致的 3D 球面花纹方程：
//     双 S 形收翼主轨、四向同心圆徽章环、左右机械翼座凹窝、新艺术斜向涡卷刻线
//   - 真实物理内凹顶点位移 + 有限差分解析法线，让每一道雕槽倒角产生真实金属高光！
// =====================================================================
static float snitchGrooveBand(float dist, float halfW)
{
	if (dist >= halfW) return 0.0f;
	float u = 1.0f - dist / halfW;
	return u * u * (3.0f - 2.0f * u);
}

static float snitchDoubleGroove(float val, float center, float gap, float hw)
{
	return glm::max(snitchGrooveBand(fabsf(val - (center - gap * 0.5f)), hw),
					snitchGrooveBand(fabsf(val - (center + gap * 0.5f)), hw));
}

static float evalSnitchBodyRadius(float x, float y, float z)
{
	float ax = fabsf(x), az = fabsf(z);
	float rX = acosf(glm::clamp(ax, 0.0f, 1.0f));
	float outSocket = smoothstepf(0.22f, 0.30f, rX);

	float g = 0.0f;
	// 1. 左右翼座同心双环 (±X)
	g = glm::max(g, snitchGrooveBand(fabsf(rX - 0.24f), 0.022f));
	g = glm::max(g, snitchGrooveBand(fabsf(rX - 0.31f), 0.015f));

	// 2. 正/背面下半球竖向双槽中脊
	float lowerMask = smoothstepf(0.10f, -0.05f, y) * smoothstepf(0.25f, 0.45f, az);
	g = glm::max(g, snitchDoubleGroove(ax, 0.042f, 0.030f, 0.014f) * lowerMask);

	// 3. 上半球中央 V 形羽冠双弧 + 上侧颊弧
	float upperMask = smoothstepf(-0.02f, 0.12f, y) * outSocket;
	float vTarget = 0.045f + 0.26f * powf(glm::clamp(y, 0.0f, 1.0f), 1.35f);
	g = glm::max(g, snitchDoubleGroove(ax - vTarget, 0.0f, 0.030f, 0.014f) * upperMask * smoothstepf(0.18f, 0.35f, az));
	float cheekArc = (y - 0.28f) + 0.38f * (ax - 0.55f) * (ax - 0.55f);
	g = glm::max(g, snitchDoubleGroove(cheekArc, 0.0f, 0.026f, 0.013f) * upperMask * smoothstepf(0.12f, 0.28f, ax));

	// 4. 参考图《金色飞贼.jpg》标志性四道层叠弯曲弧形双线壳纹
	float sideMask = outSocket * smoothstepf(0.025f, 0.065f, ax);
	float arcField = y - 0.52f * powf(ax, 1.45f) + 0.18f * (1.0f - az);
	g = glm::max(g, snitchDoubleGroove(arcField,  0.04f, 0.032f, 0.014f) * sideMask);
	g = glm::max(g, snitchDoubleGroove(arcField, -0.22f, 0.026f, 0.014f) * sideMask);
	g = glm::max(g, snitchDoubleGroove(arcField, -0.46f, 0.024f, 0.014f) * sideMask);
	g = glm::max(g, snitchDoubleGroove(arcField, -0.70f, 0.022f, 0.014f) * sideMask);

	// 左右翼座机械安装凹窝
	float socketDip = smoothstepf(0.26f, 0.10f, rX) * 0.028f;
	return 1.0f - 0.026f * g - socketDip;
}

void TriMesh::generateSnitchBody()
{
	positions.clear(); normals.clear(); texcoords.clear();
	const int slices = 72, stacks = 48;

	auto samplePt = [](float u, float v) -> glm::vec3 {
		float theta = u * 2.0f * (float)M_PI;
		float phi   = (v - 0.5f) * (float)M_PI;
		float cp = cosf(phi), sp = sinf(phi);
		float dx = cp * cosf(theta), dy = sp, dz = -cp * sinf(theta);
		float r = evalSnitchBodyRadius(dx, dy, dz);
		return glm::vec3(dx * r, dy * r, dz * r);
	};

	auto sampleN = [&](float u, float v) -> glm::vec3 {
		float du = 0.004f, dv = 0.004f;
		float vLo = glm::max(0.002f, v - dv), vHi = glm::min(0.998f, v + dv);
		glm::vec3 dU = samplePt(u + du, v) - samplePt(u - du, v);
		glm::vec3 dV = samplePt(u, vHi) - samplePt(u, vLo);
		glm::vec3 n = glm::cross(dU, dV);
		float len = glm::length(n);
		if (len < 1e-6f) {
			float theta = u * 2.0f * (float)M_PI;
			float phi   = (v - 0.5f) * (float)M_PI;
			return glm::vec3(cosf(phi) * cosf(theta), sinf(phi), -cosf(phi) * sinf(theta));
		}
		return n / len;
	};

	for (int i = 0; i < stacks; i++) {
		float v0 = (float)i / stacks, v1 = (float)(i + 1) / stacks;
		for (int j = 0; j < slices; j++) {
			float u0 = (float)j / slices, u1 = (float)(j + 1) / slices;
			glm::vec3 p00 = samplePt(u0, v0), p10 = samplePt(u1, v0);
			glm::vec3 p01 = samplePt(u0, v1), p11 = samplePt(u1, v1);
			glm::vec3 n00 = sampleN(u0, v0),  n10 = sampleN(u1, v0);
			glm::vec3 n01 = sampleN(u0, v1),  n11 = sampleN(u1, v1);
			addTriangle(p00, p10, p11, n00, n10, n11, glm::vec2(u0, v0), glm::vec2(u1, v0), glm::vec2(u1, v1));
			addTriangle(p00, p11, p01, n00, n11, n01, glm::vec2(u0, v0), glm::vec2(u1, v1), glm::vec2(u0, v1));
		}
	}
}

// 参考图《金色飞贼.jpg》优雅弧形前缘主翼骨曲线（沿 +X 舒展微拱，尖梢利落后掠）
static glm::vec3 snitchWingSpine(float t)
{
	float x = t;
	float y = 0.095f * sinf(t * (float)M_PI * 0.85f) + 0.045f * t * t;
	float z = 0.030f * sinf(t * (float)M_PI * 0.70f) - 0.18f * powf(t, 1.55f);
	return glm::vec3(x, y, z);
}

// =====================================================================
// 参照《金色飞贼.jpg》7B：古铜金弧形前缘主翼骨（从翼座纤细渐收至锋利翼尖）
// =====================================================================
void TriMesh::generateSnitchWingSpar()
{
	positions.clear(); normals.clear(); texcoords.clear();
	const int rings = 24, slices = 10;

	for (int i = 0; i < rings; i++) {
		float t0 = (float)i / rings, t1 = (float)(i + 1) / rings;
		glm::vec3 c0 = snitchWingSpine(t0), c1 = snitchWingSpine(t1);
		glm::vec3 tan0 = glm::normalize(snitchWingSpine(glm::min(1.0f, t0 + 0.02f)) - snitchWingSpine(glm::max(0.0f, t0 - 0.02f)));
		glm::vec3 tan1 = glm::normalize(snitchWingSpine(glm::min(1.0f, t1 + 0.02f)) - snitchWingSpine(glm::max(0.0f, t1 - 0.02f)));
		glm::vec3 up0 = glm::normalize(glm::cross(glm::vec3(0, 0, -1), tan0));
		glm::vec3 fwd0 = glm::cross(tan0, up0);
		glm::vec3 up1 = glm::normalize(glm::cross(glm::vec3(0, 0, -1), tan1));
		glm::vec3 fwd1 = glm::cross(tan1, up1);

		float r0 = glm::mix(0.020f, 0.0025f, powf(t0, 0.82f));
		float r1 = glm::mix(0.020f, 0.0025f, powf(t1, 0.82f));

		for (int j = 0; j < slices; j++) {
			float a0 = 2.0f * (float)M_PI * j / slices;
			float a1 = 2.0f * (float)M_PI * (j + 1) / slices;
			glm::vec3 d00 = up0 * cosf(a0) + fwd0 * sinf(a0);
			glm::vec3 d10 = up0 * cosf(a1) + fwd0 * sinf(a1);
			glm::vec3 d01 = up1 * cosf(a0) + fwd1 * sinf(a0);
			glm::vec3 d11 = up1 * cosf(a1) + fwd1 * sinf(a1);
			glm::vec3 p00 = c0 + d00 * r0, p10 = c0 + d10 * r0;
			glm::vec3 p01 = c1 + d01 * r1, p11 = c1 + d11 * r1;
			addTriangle(p00, p01, p11, d00, d01, d11, glm::vec2(t0, 0), glm::vec2(t1, 0), glm::vec2(t1, 1));
			addTriangle(p00, p11, p10, d00, d11, d10, glm::vec2(t0, 0), glm::vec2(t1, 1), glm::vec2(t0, 1));
		}
	}
}

// =====================================================================
// 参照《金色飞贼.jpg》7C：修长镰刀流线象牙香槟金薄翼（圆润宽内腹 + 尾缘标志性 V 形缺口 + 锐利翼尖）
// =====================================================================
void TriMesh::generateSnitchWing()
{
	positions.clear(); normals.clear(); texcoords.clear();
	const int segU = 36, segV = 8;

	// 参考图《金色飞贼.jpg》翅膀后缘轮廓：内侧(0.20~0.42)丰满圆弧下垂，中段优雅收腰并带一道利落 V 形缺口，外端收束为纤锐尖梢！
	auto wingChord = [](float t) -> float {
		if (t <= 0.005f || t >= 0.995f) return 0.002f;
		// 主流线翼腹包络（偏向内侧 0.30 处最宽大）
		float belly = 0.35f * powf(sinf(powf(t, 0.72f) * (float)M_PI), 1.15f);
		// 外段修长镰刀延展
		float tipTail = 0.09f * sinf(t * (float)M_PI) * (1.0f - t);
		float c = belly + tipTail;
		// 参考图翅膀后缘外中段标志性锐利 V 形小缺口 (t ≈ 0.62)
		float notchDist = fabsf(t - 0.62f);
		if (notchDist < 0.036f) {
			float nAmt = 1.0f - notchDist / 0.036f;
			c *= (1.0f - 0.46f * nAmt * nAmt);
		}
		return glm::max(0.002f, c);
	};

	auto wingPt = [&](float t, float v, float sideSign) -> glm::vec3 {
		glm::vec3 lead = snitchWingSpine(t);
		float chord = wingChord(t);
		// 翅膀平面自然向下微垂并向后掠出（呈现《金色飞贼.jpg》轻盈优雅的展翼弧面）
		float backZ  = -chord * v * 0.78f;
		float dropY  = -chord * v * 0.68f + 0.018f * sinf(v * (float)M_PI);
		float sweepX =  chord * v * 0.14f * t;
		// 翼型微薄厚度（前缘略厚、后缘渐薄）
		float thick = 0.0075f * (1.0f - 0.75f * v) * (1.0f - 0.65f * t);
		return lead + glm::vec3(sweepX, dropY + sideSign * thick * 0.65f, backZ + sideSign * thick * 0.75f);
	};

	auto emitSurface = [&](float sideSign) {
		for (int i = 0; i < segU; i++) {
			float t0 = (float)i / segU, t1 = (float)(i + 1) / segU;
			for (int j = 0; j < segV; j++) {
				float v0 = (float)j / segV, v1 = (float)(j + 1) / segV;
				glm::vec3 p00 = wingPt(t0, v0, sideSign);
				glm::vec3 p10 = wingPt(t1, v0, sideSign);
				glm::vec3 p01 = wingPt(t0, v1, sideSign);
				glm::vec3 p11 = wingPt(t1, v1, sideSign);
				glm::vec3 n = glm::cross(p10 - p00, p01 - p00) * sideSign;
				float nl = glm::length(n);
				n = (nl > 1e-6f) ? (n / nl) : glm::vec3(0.0f, sideSign * 0.65f, sideSign * 0.75f);
				if (sideSign > 0.0f) {
					addTriangle(p00, p10, p11, n, n, n, glm::vec2(t0, v0), glm::vec2(t1, v0), glm::vec2(t1, v1));
					addTriangle(p00, p11, p01, n, n, n, glm::vec2(t0, v0), glm::vec2(t1, v1), glm::vec2(t0, v1));
				}
				else {
					addTriangle(p00, p11, p10, n, n, n, glm::vec2(t0, v0), glm::vec2(t1, v1), glm::vec2(t1, v0));
					addTriangle(p00, p01, p11, n, n, n, glm::vec2(t0, v0), glm::vec2(t0, v1), glm::vec2(t1, v1));
				}
			}
		}
	};
	emitSurface(+1.0f);
	emitSurface(-1.0f);
}

// =====================================================================
// 写实雕塑化网格 8：垂褶燕尾学院帷幔（x ∈ [-0.5, 0.5], y ∈ [-1, 0]）
// =====================================================================
void TriMesh::generateClothBanner(int segX, int segY)
{
	positions.clear(); normals.clear(); texcoords.clear();
	auto pt = [&](float u, float v) -> glm::vec3 {
		float x = u - 0.5f;
		// 底部燕尾 V 形切口
		float notch = 0.16f * (1.0f - 2.0f * fabs(x));
		float y = -v * (1.0f - notch);
		// 垂向立体布料褶皱 + 微微随风外鼓
		float z = 0.045f * sin(u * (float)M_PI * 5.0f) * smoothstepf(0.0f, 0.25f, v)
				+ 0.035f * sin(v * (float)M_PI);
		return glm::vec3(x, y, z);
	};

	for (int iy = 0; iy < segY; iy++) {
		float v0 = (float)iy / segY, v1 = (float)(iy + 1) / segY;
		for (int ix = 0; ix < segX; ix++) {
			float u0 = (float)ix / segX, u1 = (float)(ix + 1) / segX;
			glm::vec3 p00 = pt(u0, v0), p10 = pt(u1, v0);
			glm::vec3 p01 = pt(u0, v1), p11 = pt(u1, v1);
			auto calcN = [&](float u, float v) {
				glm::vec3 du = pt(glm::min(u + 0.02f, 1.0f), v) - pt(glm::max(u - 0.02f, 0.0f), v);
				glm::vec3 dv = pt(u, glm::min(v + 0.02f, 1.0f)) - pt(u, glm::max(v - 0.02f, 0.0f));
				glm::vec3 n = glm::cross(dv, du);
				return (glm::length(n) > 1e-6f) ? glm::normalize(n) : glm::vec3(0, 0, 1);
			};
			glm::vec3 n00 = calcN(u0, v0), n10 = calcN(u1, v0);
			glm::vec3 n01 = calcN(u0, v1), n11 = calcN(u1, v1);
			addTriangle(p00, p01, p11, n00, n01, n11, glm::vec2(u0, 1 - v0), glm::vec2(u0, 1 - v1), glm::vec2(u1, 1 - v1));
			addTriangle(p00, p11, p10, n00, n11, n10, glm::vec2(u0, 1 - v0), glm::vec2(u1, 1 - v1), glm::vec2(u1, 1 - v0));
		}
	}
}

// =====================================================================
// 写实雕塑化网格 9：不规则垂枝苏格兰云杉/松树冠层
// =====================================================================
void TriMesh::generatePineBough(int slices, int seedOffset)
{
	positions.clear(); normals.clear(); texcoords.clear();
	glm::vec3 apex(0, 1.0f, 0);
	for (int j = 0; j < slices; j++) {
		float u0 = (float)j / slices, u1 = (float)(j + 1) / slices;
		float a0 = 2.0f * (float)M_PI * u0, a1 = 2.0f * (float)M_PI * u1;
		// 锯齿状参差枝桠半径与下垂起伏
		float r0 = 0.82f + 0.28f * sin(a0 * 5.0f + seedOffset) + 0.14f * cos(a0 * 9.0f - seedOffset);
		float r1 = 0.82f + 0.28f * sin(a1 * 5.0f + seedOffset) + 0.14f * cos(a1 * 9.0f - seedOffset);
		float d0 = -0.14f * (r0 - 0.75f);
		float d1 = -0.14f * (r1 - 0.75f);

		glm::vec3 p0(r0 * cos(a0), d0, -r0 * sin(a0));
		glm::vec3 p1(r1 * cos(a1), d1, -r1 * sin(a1));
		glm::vec3 mid0 = glm::mix(p0, apex, 0.52f) + glm::vec3(0.08f * cos(a0), 0.05f, -0.08f * sin(a0));
		glm::vec3 mid1 = glm::mix(p1, apex, 0.52f) + glm::vec3(0.08f * cos(a1), 0.05f, -0.08f * sin(a1));

		glm::vec3 n0 = glm::normalize(glm::vec3(cos(a0), 0.75f, -sin(a0)));
		glm::vec3 n1 = glm::normalize(glm::vec3(cos(a1), 0.75f, -sin(a1)));
		glm::vec3 na(0, 1, 0);
		addTriangle(p0, p1, mid1, n0, n1, n1, glm::vec2(u0, 0), glm::vec2(u1, 0), glm::vec2(u1, 0.5f));
		addTriangle(p0, mid1, mid0, n0, n1, n0, glm::vec2(u0, 0), glm::vec2(u1, 0.5f), glm::vec2(u0, 0.5f));
		addTriangle(mid0, mid1, apex, n0, n1, na, glm::vec2(u0, 0.5f), glm::vec2(u1, 0.5f), glm::vec2((u0 + u1) * 0.5f, 1));
	}
}

// =====================================================================
// 写实自然人物解剖曲面网格（平滑连续、无缝关节、去五官雕塑化质感）
// =====================================================================

// 10. 霍格沃茨巫师修身法袍上身（y ∈ [0, 0.60]，腰部收窄→胸廓饱满→自然溜肩→领口收合）
void TriMesh::generateWizardTorso()
{
	positions.clear(); normals.clear(); texcoords.clear();
	const int rings = 18, slices = 28;
	auto pt = [&](float t, float a) -> glm::vec3 {
		// t=0 腰部, t=0.55 胸廓, t=0.84 肩部最宽, t=1.0 领口收合
		float y = t * 0.60f;
		float rx, rz, shiftZ = 0.0f;
		if (t < 0.84f) {
			float k = t / 0.84f;
			rx = glm::mix(0.145f, 0.225f, smoothstepf(0.05f, 0.92f, k));
			rz = 0.115f + 0.032f * sin(k * (float)M_PI * 0.95f);
			// 自然脊柱微曲（胸微挺、背微弓）
			shiftZ = 0.014f * sin(k * (float)M_PI);
		}
		else {
			// 自然溜肩收向颈根
			float k = (t - 0.84f) / 0.16f;
			float c = cos(k * (float)M_PI * 0.5f);
			rx = glm::mix(0.072f, 0.225f, c);
			rz = glm::mix(0.070f, 0.125f, c);
			y  = 0.504f + 0.096f * sin(k * (float)M_PI * 0.5f);
		}
		// 细微布料竖向垂褶
		float fold = 1.0f + 0.028f * sin(a * 6.0f) * (1.0f - smoothstepf(0.70f, 1.0f, t));
		return glm::vec3(rx * fold * cos(a), y, shiftZ - rz * fold * sin(a));
	};

	for (int i = 0; i < rings; i++) {
		float t0 = (float)i / rings, t1 = (float)(i + 1) / rings;
		for (int j = 0; j < slices; j++) {
			float u0 = (float)j / slices, u1 = (float)(j + 1) / slices;
			float a0 = 2.0f * (float)M_PI * u0, a1 = 2.0f * (float)M_PI * u1;
			glm::vec3 p00 = pt(t0, a0), p10 = pt(t0, a1);
			glm::vec3 p01 = pt(t1, a0), p11 = pt(t1, a1);
			auto calcN = [&](float t, float a) {
				glm::vec3 dt = pt(glm::min(t + 0.02f, 0.999f), a) - pt(glm::max(t - 0.02f, 0.0f), a);
				glm::vec3 da = pt(t, a + 0.03f) - pt(t, a - 0.03f);
				glm::vec3 n = glm::cross(da, dt);
				return (glm::length(n) > 1e-6f) ? glm::normalize(n) : glm::vec3(0, 1, 0);
			};
			glm::vec3 n00 = calcN(t0, a0), n10 = calcN(t0, a1);
			glm::vec3 n01 = calcN(t1, a0), n11 = calcN(t1, a1);
			addTriangle(p00, p10, p11, n00, n10, n11, glm::vec2(u0 * 2.0f, t0 * 2.0f), glm::vec2(u1 * 2.0f, t0 * 2.0f), glm::vec2(u1 * 2.0f, t1 * 2.0f));
			addTriangle(p00, p11, p01, n00, n11, n01, glm::vec2(u0 * 2.0f, t0 * 2.0f), glm::vec2(u1 * 2.0f, t1 * 2.0f), glm::vec2(u0 * 2.0f, t1 * 2.0f));
		}
	}
}

// 11. 带平滑球形关节帽的渐变胶囊肢体（上关节位于 y=0，下关节位于 y=-len）
void TriMesh::generateCapsuleLimb(float rTop, float rBot, float len)
{
	positions.clear(); normals.clear(); texcoords.clear();
	const int capSegs = 6, bodySegs = 6, slices = 20;
	const int totalRings = capSegs + bodySegs + capSegs;

	// 沿轮廓参数生成半径 r 与纵坐标 y（从顶部极点 y=+rTop 到底部极点 y=-len-rBot）
	auto ringParam = [&](int idx, float& outY, float& outR, float& outNy, float& outNr) {
		if (idx <= capSegs) {
			float a = (float)M_PI * 0.5f * (1.0f - (float)idx / capSegs); // PI/2 -> 0
			outY  = rTop * sin(a);
			outR  = rTop * cos(a);
			outNy = sin(a);
			outNr = cos(a);
		}
		else if (idx <= capSegs + bodySegs) {
			float k = (float)(idx - capSegs) / bodySegs;
			outY = -k * len;
			// 肢体中段略带柔和肌肉曲线
			float muscle = 1.0f + 0.06f * sin(k * (float)M_PI);
			outR = glm::mix(rTop, rBot, k) * muscle;
			float slope = (rTop - rBot) / (len + 1e-4f);
			float inv = 1.0f / sqrt(1.0f + slope * slope);
			outNy = -slope * inv;
			outNr = inv;
		}
		else {
			float k = (float)(idx - capSegs - bodySegs) / capSegs; // 0 -> 1
			float a = -k * (float)M_PI * 0.5f; // 0 -> -PI/2
			outY  = -len + rBot * sin(a);
			outR  = rBot * cos(a);
			outNy = sin(a);
			outNr = cos(a);
		}
	};

	for (int i = 0; i < totalRings; i++) {
		float y0, r0, ny0, nr0, y1, r1, ny1, nr1;
		ringParam(i,     y0, r0, ny0, nr0);
		ringParam(i + 1, y1, r1, ny1, nr1);
		float v0 = (float)i / totalRings, v1 = (float)(i + 1) / totalRings;
		for (int j = 0; j < slices; j++) {
			float u0 = (float)j / slices, u1 = (float)(j + 1) / slices;
			float a0 = 2.0f * (float)M_PI * u0, a1 = 2.0f * (float)M_PI * u1;
			glm::vec3 d0(cos(a0), 0.0f, -sin(a0)), d1(cos(a1), 0.0f, -sin(a1));
			glm::vec3 p00(d0.x * r0, y0, d0.z * r0), p10(d1.x * r0, y0, d1.z * r0);
			glm::vec3 p01(d0.x * r1, y1, d0.z * r1), p11(d1.x * r1, y1, d1.z * r1);
			glm::vec3 n00 = glm::normalize(glm::vec3(d0.x * nr0, ny0, d0.z * nr0));
			glm::vec3 n10 = glm::normalize(glm::vec3(d1.x * nr0, ny0, d1.z * nr0));
			glm::vec3 n01 = glm::normalize(glm::vec3(d0.x * nr1, ny1, d0.z * nr1));
			glm::vec3 n11 = glm::normalize(glm::vec3(d1.x * nr1, ny1, d1.z * nr1));
			addTriangle(p00, p01, p11, n00, n01, n11, glm::vec2(u0, v0), glm::vec2(u0, v1), glm::vec2(u1, v1));
			addTriangle(p00, p11, p10, n00, n11, n10, glm::vec2(u0, v0), glm::vec2(u1, v1), glm::vec2(u1, v0));
		}
	}
}

// 12. 霍格沃茨宽松自然喇叭法袍前袖（肘部圆润贴合 y=0，向腕部优雅微敞）
void TriMesh::generateFlaredSleeve(float rTop, float rCuff, float len)
{
	positions.clear(); normals.clear(); texcoords.clear();
	const int rings = 12, slices = 22;
	auto pt = [&](float t, float a) -> glm::vec3 {
		// t=0 肘部圆顶, t=0.2..1.0 向袖口舒展微敞
		float y, r;
		if (t < 0.16f) {
			float ang = (float)M_PI * 0.5f * (1.0f - t / 0.16f);
			y = rTop * sin(ang);
			r = rTop * cos(ang);
		}
		else {
			float k = (t - 0.16f) / 0.84f;
			y = -k * len;
			float flare = glm::mix(rTop, rCuff, pow(k, 1.35f));
			float fold  = 1.0f + 0.04f * k * sin(a * 5.0f);
			r = flare * fold;
		}
		return glm::vec3(r * cos(a), y, -r * sin(a));
	};

	for (int i = 0; i < rings; i++) {
		float t0 = (float)i / rings, t1 = (float)(i + 1) / rings;
		for (int j = 0; j < slices; j++) {
			float u0 = (float)j / slices, u1 = (float)(j + 1) / slices;
			float a0 = 2.0f * (float)M_PI * u0, a1 = 2.0f * (float)M_PI * u1;
			glm::vec3 p00 = pt(t0, a0), p10 = pt(t0, a1);
			glm::vec3 p01 = pt(t1, a0), p11 = pt(t1, a1);
			auto calcN = [&](float t, float a) {
				glm::vec3 dt = pt(glm::min(t + 0.02f, 1.0f), a) - pt(glm::max(t - 0.02f, 0.0f), a);
				glm::vec3 da = pt(t, a + 0.03f) - pt(t, a - 0.03f);
				glm::vec3 n = glm::cross(dt, da);
				return (glm::length(n) > 1e-6f) ? glm::normalize(n) : glm::vec3(0, 1, 0);
			};
			glm::vec3 n00 = calcN(t0, a0), n10 = calcN(t0, a1);
			glm::vec3 n01 = calcN(t1, a0), n11 = calcN(t1, a1);
			addTriangle(p00, p01, p11, n00, n01, n11, glm::vec2(u0, t0), glm::vec2(u0, t1), glm::vec2(u1, t1));
			addTriangle(p00, p11, p10, n00, n11, n10, glm::vec2(u0, t0), glm::vec2(u1, t1), glm::vec2(u1, t0));
		}
	}
}

// 13. 流线雕琢皮靴（踝部中心位于 y=0，靴身向下延伸至 y=-0.10，鞋头圆润伸向 +Z）
void TriMesh::generateSculptedBoot()
{
	positions.clear(); normals.clear(); texcoords.clear();
	const int rings = 12, slices = 20;
	auto pt = [&](float t, float a) -> glm::vec3 {
		// 参数曲面变形椭球：后跟偏高圆润，前掌平滑伸长收尖，靴底平直
		float phi = (float)M_PI * (t - 0.5f); // -PI/2(底) -> +PI/2(顶)
		float cp = cos(phi), sp = sin(phi);
		float x = 0.056f * cp * cos(a);
		float zBase = -cp * sin(a);
		// 前掌 (+Z) 伸长至 +0.16，后跟 (-Z) 约 -0.065
		float z = (zBase > 0.0f) ? (zBase * 0.165f) : (zBase * 0.068f);
		float y = -0.055f + 0.052f * sp;
		// 鞋头压低流线化、靴底压平
		if (zBase > 0.15f && sp > 0.0f) {
			y -= 0.022f * smoothstepf(0.15f, 0.9f, zBase) * sp;
		}
		if (y < -0.095f) y = -0.095f;
		// 窄化前鞋尖
		if (zBase > 0.3f) {
			x *= (1.0f - 0.32f * smoothstepf(0.3f, 1.0f, zBase));
		}
		return glm::vec3(x, y, z);
	};

	for (int i = 0; i < rings; i++) {
		float t0 = (float)i / rings, t1 = (float)(i + 1) / rings;
		for (int j = 0; j < slices; j++) {
			float u0 = (float)j / slices, u1 = (float)(j + 1) / slices;
			float a0 = 2.0f * (float)M_PI * u0, a1 = 2.0f * (float)M_PI * u1;
			glm::vec3 p00 = pt(t0, a0), p10 = pt(t0, a1);
			glm::vec3 p01 = pt(t1, a0), p11 = pt(t1, a1);
			auto calcN = [&](float t, float a) {
				glm::vec3 dt = pt(glm::min(t + 0.02f, 0.999f), a) - pt(glm::max(t - 0.02f, 0.001f), a);
				glm::vec3 da = pt(t, a + 0.03f) - pt(t, a - 0.03f);
				glm::vec3 n = glm::cross(da, dt);
				return (glm::length(n) > 1e-6f) ? glm::normalize(n) : glm::vec3(0, 1, 0);
			};
			glm::vec3 n00 = calcN(t0, a0), n10 = calcN(t0, a1);
			glm::vec3 n01 = calcN(t1, a0), n11 = calcN(t1, a1);
			addTriangle(p00, p10, p11, n00, n10, n11, glm::vec2(u0, t0), glm::vec2(u1, t0), glm::vec2(u1, t1));
			addTriangle(p00, p11, p01, n00, n11, n01, glm::vec2(u0, t0), glm::vec2(u1, t1), glm::vec2(u0, t1));
		}
	}
}

// 14. 平滑修长手掌（腕部位于 y=0，掌指自然向下微收并向前微弯）
void TriMesh::generateSculptedHand()
{
	positions.clear(); normals.clear(); texcoords.clear();
	const int rings = 10, slices = 16;
	auto pt = [&](float t, float a) -> glm::vec3 {
		float phi = (float)M_PI * (t - 0.5f);
		float cp = cos(phi), sp = sin(phi);
		float y = -0.065f + 0.068f * sp;
		float taper = 1.0f - 0.35f * smoothstepf(0.0f, -1.0f, sp);
		float x = 0.030f * cp * cos(a) * taper;
		float z = -0.044f * cp * sin(a) * taper + 0.015f * (1.0f - sp) * (1.0f - sp) * 0.25f;
		return glm::vec3(x, y, z);
	};

	for (int i = 0; i < rings; i++) {
		float t0 = (float)i / rings, t1 = (float)(i + 1) / rings;
		for (int j = 0; j < slices; j++) {
			float u0 = (float)j / slices, u1 = (float)(j + 1) / slices;
			float a0 = 2.0f * (float)M_PI * u0, a1 = 2.0f * (float)M_PI * u1;
			glm::vec3 p00 = pt(t0, a0), p10 = pt(t0, a1);
			glm::vec3 p01 = pt(t1, a0), p11 = pt(t1, a1);
			auto calcN = [&](float t, float a) {
				glm::vec3 dt = pt(glm::min(t + 0.02f, 0.999f), a) - pt(glm::max(t - 0.02f, 0.001f), a);
				glm::vec3 da = pt(t, a + 0.03f) - pt(t, a - 0.03f);
				glm::vec3 n = glm::cross(da, dt);
				return (glm::length(n) > 1e-6f) ? glm::normalize(n) : glm::vec3(0, 1, 0);
			};
			glm::vec3 n00 = calcN(t0, a0), n10 = calcN(t0, a1);
			glm::vec3 n01 = calcN(t1, a0), n11 = calcN(t1, a1);
			addTriangle(p00, p10, p11, n00, n10, n11, glm::vec2(u0, t0), glm::vec2(u1, t0), glm::vec2(u1, t1));
			addTriangle(p00, p11, p01, n00, n11, n01, glm::vec2(u0, t0), glm::vec2(u1, t1), glm::vec2(u0, t1));
		}
	}
}

// 15. 去五官柔和雕塑感头部（自然卵形颅骨与微微收窄下颌轮廓，不绘制具体五官）
void TriMesh::generateSculptedHead()
{
	positions.clear(); normals.clear(); texcoords.clear();
	const int rings = 16, slices = 24;
	auto pt = [&](float t, float a) -> glm::vec3 {
		float phi = (float)M_PI * (t - 0.5f); // -PI/2 下颌 -> +PI/2 头顶
		float cp = cos(phi), sp = sin(phi);
		// 下半部柔和收窄模拟自然下颌线，后脑微饱满，无具体五官凹凸
		float jawTaper = (sp < 0.0f) ? (1.0f - 0.24f * (-sp)) : 1.0f;
		float x = 0.112f * cp * cos(a) * jawTaper;
		float y = 0.142f * sp;
		float zDir = -cp * sin(a);
		float z = zDir * ((zDir > 0.0f) ? 0.120f : 0.132f) * jawTaper;
		return glm::vec3(x, y, z);
	};

	for (int i = 0; i < rings; i++) {
		float t0 = (float)i / rings, t1 = (float)(i + 1) / rings;
		for (int j = 0; j < slices; j++) {
			float u0 = (float)j / slices, u1 = (float)(j + 1) / slices;
			float a0 = 2.0f * (float)M_PI * u0, a1 = 2.0f * (float)M_PI * u1;
			glm::vec3 p00 = pt(t0, a0), p10 = pt(t0, a1);
			glm::vec3 p01 = pt(t1, a0), p11 = pt(t1, a1);
			auto calcN = [&](float t, float a) {
				glm::vec3 dt = pt(glm::min(t + 0.02f, 0.999f), a) - pt(glm::max(t - 0.02f, 0.001f), a);
				glm::vec3 da = pt(t, a + 0.03f) - pt(t, a - 0.03f);
				glm::vec3 n = glm::cross(da, dt);
				return (glm::length(n) > 1e-6f) ? glm::normalize(n) : glm::vec3(0, 1, 0);
			};
			glm::vec3 n00 = calcN(t0, a0), n10 = calcN(t0, a1);
			glm::vec3 n01 = calcN(t1, a0), n11 = calcN(t1, a1);
			addTriangle(p00, p10, p11, n00, n10, n11, glm::vec2(u0, t0), glm::vec2(u1, t0), glm::vec2(u1, t1));
			addTriangle(p00, p11, p01, n00, n11, n01, glm::vec2(u0, t0), glm::vec2(u1, t1), glm::vec2(u0, t1));
		}
	}
}

// =====================================================================
// 写实雕塑化网格 16：霍格沃茨雕刻魔杖（沿 +Z 延伸，z ∈ [0, 0.44]）
//   - z ∈ [0.00, 0.12]：精致雕纹手柄与微凸木结护环
//   - z ∈ [0.12, 0.44]：流线收细至纤巧杖尖
// =====================================================================
void TriMesh::generateWand()
{
	positions.clear(); normals.clear(); texcoords.clear();
	const int rings = 20, slices = 14;
	const float len = 0.44f;

	auto radiusAt = [](float t) -> float {
		if (t < 0.04f) {
			// 杖尾圆润收口
			return 0.0115f * sqrtf(glm::max(0.05f, t / 0.04f));
		}
		else if (t < 0.28f) {
			// 雕纹握柄 + 微微隆起的古典指环装饰
			float u = (t - 0.04f) / 0.24f;
			float grip = 0.0115f + 0.0022f * sinf(u * (float)M_PI * 3.0f);
			float collar = 0.0028f * expf(-powf((u - 0.92f) * 9.0f, 2.0f));
			return grip + collar;
		}
		else {
			// 细长渐尖杖身直至纤细杖尖
			float u = (t - 0.28f) / 0.72f;
			float r = glm::mix(0.0102f, 0.0036f, powf(u, 0.85f));
			if (t > 0.97f) r *= (1.0f - (t - 0.97f) / 0.03f * 0.65f);
			return r;
		}
	};

	for (int i = 0; i < rings; i++) {
		float t0 = (float)i / rings, t1 = (float)(i + 1) / rings;
		float z0 = t0 * len, z1 = t1 * len;
		float r0 = radiusAt(t0), r1 = radiusAt(t1);
		for (int j = 0; j < slices; j++) {
			float u0 = (float)j / slices, u1 = (float)(j + 1) / slices;
			float a0 = 2.0f * (float)M_PI * u0, a1 = 2.0f * (float)M_PI * u1;
			glm::vec3 d0(cosf(a0), sinf(a0), 0.0f);
			glm::vec3 d1(cosf(a1), sinf(a1), 0.0f);
			glm::vec3 p00 = glm::vec3(0, 0, z0) + d0 * r0;
			glm::vec3 p10 = glm::vec3(0, 0, z0) + d1 * r0;
			glm::vec3 p01 = glm::vec3(0, 0, z1) + d0 * r1;
			glm::vec3 p11 = glm::vec3(0, 0, z1) + d1 * r1;
			addTriangle(p00, p10, p11, d0, d1, d1, glm::vec2(u0, t0 * 2.0f), glm::vec2(u1, t0 * 2.0f), glm::vec2(u1, t1 * 2.0f));
			addTriangle(p00, p11, p01, d0, d1, d0, glm::vec2(u0, t0 * 2.0f), glm::vec2(u1, t1 * 2.0f), glm::vec2(u0, t1 * 2.0f));
		}
	}
}

// =====================================================================
// 写实雕塑化网格 17：精致 15 瓣自然弯折草叶簇（配 grass_blade.png 叶脉透明镂空纹理）
//   - 带中肋微折角与高低错落草穗，根部固定 y=0（uv.y=0），叶尖（uv.y=1）随风轻摆
// =====================================================================
void TriMesh::generateGrassTuft()
{
	positions.clear(); normals.clear(); texcoords.clear();
	const int blades = 15;
	const int segs = 4;

	for (int i = 0; i < blades; i++) {
		float ang  = (2.0f * (float)M_PI * i) / (float)blades + 0.34f * sinf(i * 2.7f);
		float h    = (i < 13) ? (0.48f + 0.44f * (0.5f + 0.5f * sinf(i * 4.1f + 0.8f)))
							  : (1.05f + 0.22f * cosf(i * 3.1f));
		float lean = (i < 13) ? (0.24f + 0.28f * (0.5f + 0.5f * cosf(i * 3.3f))) : 0.36f;
		float w    = (i < 13) ? (0.095f + 0.032f * sinf(i * 1.9f)) : 0.068f;
		float offR = (i % 4 == 0) ? 0.02f : (0.07f + 0.045f * (i % 3));

		glm::vec3 rad(cosf(ang), 0.0f, sinf(ang));
		glm::vec3 tan(-sinf(ang), 0.0f, cosf(ang));
		glm::vec3 baseC = rad * offR;

		for (int s = 0; s < segs; s++) {
			float v0 = (float)s / (float)segs;
			float v1 = (float)(s + 1) / (float)segs;
			float w0 = w * (1.0f - 0.65f * v0);
			float w1 = w * (1.0f - 0.65f * v1);

			glm::vec3 c0 = baseC + rad * (lean * powf(v0, 1.45f)) + glm::vec3(0.0f, h * v0, 0.0f);
			glm::vec3 c1 = baseC + rad * (lean * powf(v1, 1.45f)) + glm::vec3(0.0f, h * v1, 0.0f);
			glm::vec3 rib0 = c0 + glm::vec3(0.0f, 0.008f, 0.0f) - rad * (w0 * 0.14f);
			glm::vec3 rib1 = c1 + glm::vec3(0.0f, 0.008f, 0.0f) - rad * (w1 * 0.14f);

			glm::vec3 l0 = c0 - tan * w0, r0 = c0 + tan * w0;
			glm::vec3 l1 = c1 - tan * w1, r1 = c1 + tan * w1;

			glm::vec3 nL = glm::normalize(glm::vec3(rad.x * 0.35f - tan.x * 0.25f, 0.90f, rad.z * 0.35f - tan.z * 0.25f));
			glm::vec3 nR = glm::normalize(glm::vec3(rad.x * 0.35f + tan.x * 0.25f, 0.90f, rad.z * 0.35f + tan.z * 0.25f));
			glm::vec3 nC = glm::normalize(nL + nR);

			addTriangle(l0, rib0, rib1, nL, nC, nC, glm::vec2(0.0f, v0), glm::vec2(0.5f, v0), glm::vec2(0.5f, v1));
			addTriangle(l0, rib1, l1,   nL, nC, nL, glm::vec2(0.0f, v0), glm::vec2(0.5f, v1), glm::vec2(0.0f, v1));
			addTriangle(rib0, r0, r1,   nC, nR, nR, glm::vec2(0.5f, v0), glm::vec2(1.0f, v0), glm::vec2(1.0f, v1));
			addTriangle(rib0, r1, rib1, nC, nR, nC, glm::vec2(0.5f, v0), glm::vec2(1.0f, v1), glm::vec2(0.5f, v1));
		}
	}
}

// =====================================================================
// 写实雕塑化网格 18：双面矩形学院主旗（x ∈ [0, 1], y ∈ [-0.5, 0.5]）
//   - x=0 固定在旗杆侧，配合顶点着色器温和风浪实现自然柔和飘动
//   - 正反双面完整映射 3:2 学院素材图案，任意角度观看皆清晰无镜像错乱
// =====================================================================
void TriMesh::generateHouseFlag(int segX, int segY)
{
	positions.clear(); normals.clear(); texcoords.clear();
	const float halfThick = 0.006f;

	for (int iy = 0; iy < segY; iy++) {
		float v0 = (float)iy / segY, v1 = (float)(iy + 1) / segY;
		float y0 = v0 - 0.5f, y1 = v1 - 0.5f;
		for (int ix = 0; ix < segX; ix++) {
			float u0 = (float)ix / segX, u1 = (float)(ix + 1) / segX;
			// 正面 (+Z)
			glm::vec3 nF(0.0f, 0.0f, 1.0f);
			glm::vec3 f00(u0, y0, halfThick), f10(u1, y0, halfThick);
			glm::vec3 f01(u0, y1, halfThick), f11(u1, y1, halfThick);
			addTriangle(f00, f10, f11, nF, nF, nF, glm::vec2(u0, v0), glm::vec2(u1, v0), glm::vec2(u1, v1));
			addTriangle(f00, f11, f01, nF, nF, nF, glm::vec2(u0, v0), glm::vec2(u1, v1), glm::vec2(u0, v1));

			// 背面 (-Z，同样正向展示院徽，不水平翻转失真）
			glm::vec3 nB(0.0f, 0.0f, -1.0f);
			glm::vec3 b00(u0, y0, -halfThick), b10(u1, y0, -halfThick);
			glm::vec3 b01(u0, y1, -halfThick), b11(u1, y1, -halfThick);
			addTriangle(b00, b11, b10, nB, nB, nB, glm::vec2(1.0f - u0, v0), glm::vec2(1.0f - u1, v1), glm::vec2(1.0f - u1, v0));
			addTriangle(b00, b01, b11, nB, nB, nB, glm::vec2(1.0f - u0, v0), glm::vec2(1.0f - u0, v1), glm::vec2(1.0f - u1, v1));
		}
	}
}

// =====================================================================
// 写实雕塑化网格 19：环形通道风化石板地面（椭圆环带，沿真实弧长无缝整数平铺 UV）
// =====================================================================
void TriMesh::generateEllipticalRing(int segs, float aIn, float bIn, float aOut, float bOut,
									 float yHeight, float uTiles, float vTiles)
{
	positions.clear(); normals.clear(); texcoords.clear();
	if (segs < 8) segs = 8;

	// 计算中心椭圆弧长累计表，使 UV 沿椭圆长短轴不拉伸、接缝处严格为整数环数 uTiles
	std::vector<float> cumArc(segs + 1, 0.0f);
	float aMid = 0.5f * (aIn + aOut);
	float bMid = 0.5f * (bIn + bOut);
	for (int i = 0; i < segs; i++) {
		float t0 = 2.0f * (float)M_PI * i / segs;
		float t1 = 2.0f * (float)M_PI * (i + 1) / segs;
		float dx = aMid * (cosf(t1) - cosf(t0));
		float dz = bMid * (sinf(t1) - sinf(t0));
		cumArc[i + 1] = cumArc[i] + sqrtf(dx * dx + dz * dz);
	}
	float totalArc = cumArc[segs];
	if (totalArc < 1e-4f) totalArc = 1.0f;

	glm::vec3 upN(0.0f, 1.0f, 0.0f);
	for (int i = 0; i < segs; i++) {
		float t0 = 2.0f * (float)M_PI * i / segs;
		float t1 = 2.0f * (float)M_PI * (i + 1) / segs;
		float u0 = (cumArc[i] / totalArc) * uTiles;
		float u1 = (cumArc[i + 1] / totalArc) * uTiles;

		glm::vec3 pIn0(aIn * cosf(t0), yHeight, bIn * sinf(t0));
		glm::vec3 pIn1(aIn * cosf(t1), yHeight, bIn * sinf(t1));
		glm::vec3 pOut0(aOut * cosf(t0), yHeight, bOut * sinf(t0));
		glm::vec3 pOut1(aOut * cosf(t1), yHeight, bOut * sinf(t1));

		addTriangle(pIn0, pIn1, pOut1, upN, upN, upN,
					glm::vec2(u0, 0.0f), glm::vec2(u1, 0.0f), glm::vec2(u1, vTiles));
		addTriangle(pIn0, pOut1, pOut0, upN, upN, upN,
					glm::vec2(u0, 0.0f), glm::vec2(u1, vTiles), glm::vec2(u0, vTiles));
	}
}

// =====================================================================
// 写实雕塑化网格 20：双面细分织物波浪三角小彩旗（底边 [-0.5, 0.5] 在 y=0，旗尖 y=-1）
//   - uv.y = 0 在顶部绳边（锚固端），uv.y = 1 在旗尖（随微风柔和飘动端）
// =====================================================================
void TriMesh::generatePennantTriangle()
{
	positions.clear(); normals.clear(); texcoords.clear();
	const int segU = 4, segV = 5;
	const float zOff = 0.005f;

	auto pt = [&](float u, float v, float sideSign) -> glm::vec3 {
		float x = (u - 0.5f) * (1.0f - v);
		float y = -v;
		float wave = 0.022f * sinf(u * (float)M_PI * 2.0f) * v + 0.015f * sinf(v * (float)M_PI);
		return glm::vec3(x, y, sideSign * zOff + wave);
	};

	for (int iv = 0; iv < segV; iv++) {
		float v0 = (float)iv / (float)segV, v1 = (float)(iv + 1) / (float)segV;
		for (int iu = 0; iu < segU; iu++) {
			float u0 = (float)iu / (float)segU, u1 = (float)(iu + 1) / (float)segU;
			// 正面
			glm::vec3 f00 = pt(u0, v0,  1.0f), f10 = pt(u1, v0,  1.0f);
			glm::vec3 f01 = pt(u0, v1,  1.0f), f11 = pt(u1, v1,  1.0f);
			glm::vec3 nF = glm::normalize(glm::vec3(0.08f * cosf(u0 * 6.28f), 0.12f, 1.0f));
			addTriangle(f00, f01, f11, nF, nF, nF, glm::vec2(u0, v0), glm::vec2(u0, v1), glm::vec2(u1, v1));
			addTriangle(f00, f11, f10, nF, nF, nF, glm::vec2(u0, v0), glm::vec2(u1, v1), glm::vec2(u1, v0));

			// 背面
			glm::vec3 b00 = pt(u0, v0, -1.0f), b10 = pt(u1, v0, -1.0f);
			glm::vec3 b01 = pt(u0, v1, -1.0f), b11 = pt(u1, v1, -1.0f);
			glm::vec3 nB = -nF;
			addTriangle(b00, b11, b01, nB, nB, nB, glm::vec2(u0, v0), glm::vec2(u1, v1), glm::vec2(u0, v1));
			addTriangle(b00, b10, b11, nB, nB, nB, glm::vec2(u0, v0), glm::vec2(u1, v0), glm::vec2(u1, v1));
		}
	}
}

// =====================================================================
// 写实雕塑化网格 21 & 22：苏格兰高地精致乔木（树干与多层枝桠骨架 + 附着枝梢的叶羽片簇）
//   - 21A generateTreeTrunkBranches：带根部抓地隆起、18 根螺旋大枝与 20 根分叉小枝
//   - 21B generateTreeCanopyFronds ：在每根实际树枝末端生成交叉/微弯针叶羽片簇
// =====================================================================
struct TreeBranchSeg {
	glm::vec3 base, tip, right, up;
	float r0, r1;
	bool isTrunk;
};

static void buildTreeSkeleton(int variant, std::vector<TreeBranchSeg>& out)
{
	out.clear();
	const float spreadMul = (variant == 0) ? 1.00f : 1.24f;
	const float bendBias  = (variant == 0) ? 0.08f : 0.18f;

	// 1. 分 6 节主树干（自然 S 形微曲与渐细，y ∈ [0, 7.6]）
	const int trunkSegs = 6;
	const float trunkH = (variant == 0) ? 7.6f : 7.0f;
	glm::vec3 prevC(0.0f, 0.0f, 0.0f);
	float prevR = (variant == 0) ? 0.34f : 0.38f;
	for (int s = 1; s <= trunkSegs; s++) {
		float t = (float)s / (float)trunkSegs;
		float y = t * trunkH;
		float swayX = bendBias * sinf(t * (float)M_PI * 1.1f);
		float swayZ = bendBias * 0.65f * cosf(t * (float)M_PI * 1.4f + variant * 1.3f) - bendBias * 0.65f;
		glm::vec3 curC(swayX, y, swayZ);
		float curR = prevR * ((s == trunkSegs) ? 0.32f : 0.72f);
		if (s == 1) curR = 0.24f;

		glm::vec3 dir = glm::normalize(curC - prevC);
		glm::vec3 ref = (fabsf(dir.x) < 0.85f) ? glm::vec3(1, 0, 0) : glm::vec3(0, 0, 1);
		glm::vec3 right = glm::normalize(glm::cross(ref, dir));
		glm::vec3 up    = glm::cross(dir, right);
		out.push_back({ prevC, curC, right, up, (s == 1) ? 0.38f : prevR, curR, true });
		prevC = curC;
		prevR = curR;
	}

	// 2. 18 根斐波那契螺旋主树枝 + 20 根分叉次级侧枝（枝桠走向清晰可见）
	const int numLimbs = 18;
	const float goldenAng = 2.39996f;
	for (int i = 0; i < numLimbs; i++) {
		float frac = (float)i / (float)(numLimbs - 1);
		float hFrac = 0.25f + 0.68f * frac;
		float attachY = hFrac * trunkH;
		float trunkOffX = bendBias * sinf(hFrac * (float)M_PI * 1.1f);
		float trunkOffZ = bendBias * 0.65f * cosf(hFrac * (float)M_PI * 1.4f + variant * 1.3f) - bendBias * 0.65f;
		glm::vec3 root(trunkOffX, attachY, trunkOffZ);

		float az = i * goldenAng + variant * 1.15f;
		glm::vec3 radH(cosf(az), 0.0f, sinf(az));
		glm::vec3 sideH(-sinf(az), 0.0f, cosf(az));

		// 低枝舒展微垂、中枝平展微翘、顶枝斜指苍穹
		float elevDeg = -10.0f + 56.0f * powf(frac, 1.15f);
		float elevRad = glm::radians(elevDeg);
		float limbLen = (2.65f - 1.68f * frac) * spreadMul * (0.88f + 0.22f * sinf(i * 2.1f));

		glm::vec3 midDir = glm::normalize(radH * cosf(elevRad) + glm::vec3(0.0f, sinf(elevRad), 0.0f));
		glm::vec3 midPt  = root + midDir * (limbLen * 0.54f);
		glm::vec3 tipDir = glm::normalize(midDir + glm::vec3(0.0f, 0.28f, 0.0f) + sideH * (0.14f * sinf(i * 3.7f)));
		glm::vec3 tipPt  = midPt + tipDir * (limbLen * 0.50f);

		float rBase = 0.092f * (1.0f - 0.58f * frac);
		float rMid  = rBase * 0.58f;
		float rTip  = rBase * 0.24f;

		glm::vec3 r1 = glm::normalize(glm::cross(glm::vec3(0, 1, 0), midDir));
		glm::vec3 u1 = glm::cross(midDir, r1);
		out.push_back({ root, midPt, r1, u1, rBase, rMid, false });

		glm::vec3 r2 = glm::normalize(glm::cross(glm::vec3(0, 1, 0), tipDir));
		glm::vec3 u2 = glm::cross(tipDir, r2);
		out.push_back({ midPt, tipPt, r2, u2, rMid, rTip, false });

		// 左右分叉次级细枝（从大枝中段岔出）
		for (int s = -1; s <= 1; s += 2) {
			if (s == -1 && (i % 3 == 2)) continue;
			glm::vec3 subDir = glm::normalize(midDir * 0.72f + sideH * (s * 0.58f) + glm::vec3(0.0f, 0.22f, 0.0f));
			float subLen = limbLen * 0.48f;
			glm::vec3 subTip = midPt + subDir * subLen;
			glm::vec3 rs = glm::normalize(glm::cross(glm::vec3(0, 1, 0), subDir));
			glm::vec3 us = glm::cross(subDir, rs);
			out.push_back({ midPt, subTip, rs, us, rMid * 0.72f, rTip * 0.62f, false });
		}
	}
}

void TriMesh::generateTreeTrunkBranches(int variant)
{
	positions.clear(); normals.clear(); texcoords.clear();
	std::vector<TreeBranchSeg> segs;
	buildTreeSkeleton(variant, segs);

	for (size_t i = 0; i < segs.size(); i++) {
		const TreeBranchSeg& b = segs[i];
		int slices = b.isTrunk ? 10 : 6;
		float len = glm::length(b.tip - b.base);
		float vTiles = glm::max(0.4f, len * (b.isTrunk ? 0.9f : 0.7f));
		for (int j = 0; j < slices; j++) {
			float u0 = (float)j / (float)slices, u1 = (float)(j + 1) / (float)slices;
			float a0 = 2.0f * (float)M_PI * u0, a1 = 2.0f * (float)M_PI * u1;

			// 底层主树干根部抓地凹槽起伏
			float flare0 = (b.isTrunk && b.base.y < 0.1f) ? (1.0f + 0.28f * cosf(a0 * 5.0f)) : 1.0f;
			float flare1 = (b.isTrunk && b.base.y < 0.1f) ? (1.0f + 0.28f * cosf(a1 * 5.0f)) : 1.0f;

			glm::vec3 n0 = b.right * cosf(a0) + b.up * sinf(a0);
			glm::vec3 n1 = b.right * cosf(a1) + b.up * sinf(a1);
			glm::vec3 p00 = b.base + n0 * (b.r0 * flare0);
			glm::vec3 p10 = b.base + n1 * (b.r0 * flare1);
			glm::vec3 p01 = b.tip  + n0 * b.r1;
			glm::vec3 p11 = b.tip  + n1 * b.r1;

			addTriangle(p00, p10, p11, n0, n1, n1,
						glm::vec2(u0 * (b.isTrunk ? 2.0f : 1.0f), 0.0f),
						glm::vec2(u1 * (b.isTrunk ? 2.0f : 1.0f), 0.0f),
						glm::vec2(u1 * (b.isTrunk ? 2.0f : 1.0f), vTiles));
			addTriangle(p00, p11, p01, n0, n1, n0,
						glm::vec2(u0 * (b.isTrunk ? 2.0f : 1.0f), 0.0f),
						glm::vec2(u1 * (b.isTrunk ? 2.0f : 1.0f), vTiles),
						glm::vec2(u0 * (b.isTrunk ? 2.0f : 1.0f), vTiles));
		}
	}
}

void TriMesh::generateTreeCanopyFronds(int variant)
{
	positions.clear(); normals.clear(); texcoords.clear();
	std::vector<TreeBranchSeg> segs;
	buildTreeSkeleton(variant, segs);

	auto emitFrondFan = [&](const glm::vec3& anchor, const glm::vec3& fwdRaw, float scaleLen, float scaleW) {
		glm::vec3 fwd = glm::normalize(fwdRaw);
		glm::vec3 ref = (fabsf(fwd.y) < 0.90f) ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
		glm::vec3 side = glm::normalize(glm::cross(ref, fwd));
		glm::vec3 up   = glm::cross(fwd, side);

		// 每簇放置 2 片交叉略微弯拱的针叶羽片，从各视角看都饱满立体
		for (int plane = 0; plane < 2; plane++) {
			float rollAng = (plane == 0) ? 0.24f : -0.82f;
			glm::vec3 span = side * cosf(rollAng) + up * sinf(rollAng);
			glm::vec3 norm = glm::normalize(-side * sinf(rollAng) + up * cosf(rollAng));

			glm::vec3 bL = anchor - span * (scaleW * 0.5f);
			glm::vec3 bR = anchor + span * (scaleW * 0.5f);
			glm::vec3 mC = anchor + fwd * (scaleLen * 0.52f) + norm * (scaleLen * 0.08f);
			glm::vec3 mL = mC - span * (scaleW * 0.56f) - norm * (scaleW * 0.06f);
			glm::vec3 mR = mC + span * (scaleW * 0.56f) - norm * (scaleW * 0.06f);
			glm::vec3 tL = anchor + fwd * scaleLen - span * (scaleW * 0.44f) - norm * (scaleLen * 0.05f);
			glm::vec3 tR = anchor + fwd * scaleLen + span * (scaleW * 0.44f) - norm * (scaleLen * 0.05f);

			addTriangle(bL, bR, mR, norm, norm, norm, glm::vec2(0, 0), glm::vec2(1, 0), glm::vec2(1, 0.52f));
			addTriangle(bL, mR, mL, norm, norm, norm, glm::vec2(0, 0), glm::vec2(1, 0.52f), glm::vec2(0, 0.52f));
			addTriangle(mL, mR, tR, norm, norm, norm, glm::vec2(0, 0.52f), glm::vec2(1, 0.52f), glm::vec2(1, 1));
			addTriangle(mL, tR, tL, norm, norm, norm, glm::vec2(0, 0.52f), glm::vec2(1, 1), glm::vec2(0, 1));
		}
	};

	for (size_t i = 0; i < segs.size(); i++) {
		const TreeBranchSeg& b = segs[i];
		if (b.isTrunk) {
			// 主干最高梢加顶冠针叶簇
			if (i == 5) {
				emitFrondFan(b.tip - glm::vec3(0.0f, 0.45f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f), 1.65f, 1.35f);
			}
			continue;
		}
		float len = glm::length(b.tip - b.base);
		// 保留近树干内段裸露粗枝可见走向，仅在树枝中远段至梢头簇生丰富枝叶
		glm::vec3 anchor = glm::mix(b.base, b.tip, 0.28f);
		emitFrondFan(anchor, b.tip - b.base, glm::max(1.25f, len * 1.18f), glm::max(1.15f, len * 1.05f));
	}
}

void TriMesh::generateHighlandRock()
{
	positions.clear(); normals.clear(); texcoords.clear();
	const int slices = 16, stacks = 10;

	auto rockPt = [](float u, float v) -> glm::vec3 {
		float phi = v * (float)M_PI;
		float th  = u * 2.0f * (float)M_PI;
		glm::vec3 d(sinf(phi) * cosf(th), cosf(phi), sinf(phi) * sinf(th));
		// 冰川棱面削切与层状岩理凹凸
		float strata = 1.0f + 0.14f * cosf(d.y * 5.5f + d.x * 2.2f);
		float facets = 0.88f + 0.22f * fabsf(sinf(d.x * 2.7f + d.z * 1.9f))
							 + 0.14f * cosf(d.z * 3.4f - d.y * 2.3f);
		glm::vec3 p = d * (strata * facets);
		if (p.y < -0.35f) p.y = -0.35f + (p.y + 0.35f) * 0.25f;
		return p;
	};

	for (int iy = 0; iy < stacks; iy++) {
		float v0 = (float)iy / (float)stacks, v1 = (float)(iy + 1) / (float)stacks;
		for (int ix = 0; ix < slices; ix++) {
			float u0 = (float)ix / (float)slices, u1 = (float)(ix + 1) / (float)slices;
			glm::vec3 a = rockPt(u0, v0), b = rockPt(u1, v0);
			glm::vec3 c = rockPt(u1, v1), d = rockPt(u0, v1);
			// 锐利棱面石块法线
			addQuadFlat(a, d, c, b, 0.35f, 0.35f);
		}
	}
}

// =====================================================================
// 写实雕塑化网格 23：霍格沃茨棱面收腰尖塔顶（4 面方锥 / 8 面八角锥）
//   - 内切圆（平面对边半距）在底沿基准为 1.0，flared=true 时底檐优雅外挑至 1.12 并柔和收腰尖耸至 y=1.0
//   - 每面采用独立锐利法线，阳光/火光下呈清晰建筑折棱与瓦片受光感，底部封口防穿帮
// =====================================================================
void TriMesh::generateTowerSpireRoof(int sides, bool flared, int parity)
{
	positions.clear(); normals.clear(); texcoords.clear();
	if (sides < 3) sides = 4;

	const int rings = 10;
	const int cols  = 8;
	const float cornerScale = 1.0f / cosf((float)M_PI / (float)sides);
	const float phaseOffset = (sides == 4) ? ((float)M_PI * 0.25f) : ((float)M_PI / (float)sides);

	auto rFrac = [&](float t) -> float {
		if (!flared) return 1.0f - t;
		return (1.0f - t) * (1.0f - 0.16f * sinf(t * (float)M_PI)) * (1.0f + 0.12f * powf(1.0f - t, 3.0f));
	};

	// Precompute cumulative slant arc length along flared profile
	const float worldHOverR = 2.15f;
	float sArc[11];
	sArc[0] = 0.0f;
	for (int r = 0; r < rings; r++) {
		float t0 = (float)r / (float)rings;
		float t1 = (float)(r + 1) / (float)rings;
		float dr = rFrac(t1) - rFrac(t0);
		float dy = worldHOverR * (t1 - t0);
		sArc[r + 1] = sArc[r] + sqrtf(dr * dr + dy * dy);
	}
	float sTotal = (sArc[rings] > 1e-5f) ? sArc[rings] : 1.0f;

	glm::vec3 apex(0.0f, 1.0f, 0.0f);
	glm::vec3 down(0.0f, -1.0f, 0.0f);

	for (int j = 0; j < sides; j++) {
		if (parity >= 0 && (j % 2) != parity) continue;
		float u0 = (float)j / (float)sides;
		float u1 = (float)(j + 1) / (float)sides;
		float a0 = 2.0f * (float)M_PI * u0 + phaseOffset;
		float a1 = 2.0f * (float)M_PI * u1 + phaseOffset;
		glm::vec3 dir0(cosf(a0) * cornerScale, 0.0f, -sinf(a0) * cornerScale);
		glm::vec3 dir1(cosf(a1) * cornerScale, 0.0f, -sinf(a1) * cornerScale);

		for (int r = 0; r < rings; r++) {
			float t0 = (float)r / (float)rings;
			float t1 = (float)(r + 1) / (float)rings;
			float rad0 = rFrac(t0);
			float rad1 = rFrac(t1);

			float v0 = sArc[r] / sTotal;
			float v1 = sArc[r + 1] / sTotal;

			glm::vec3 b0 = dir0 * rad0 + glm::vec3(0.0f, t0, 0.0f);
			glm::vec3 b1 = dir1 * rad0 + glm::vec3(0.0f, t0, 0.0f);

			if (r == rings - 1) {
				glm::vec3 n = glm::cross(b1 - b0, apex - b0);
				float nL = glm::length(n);
				n = (nL > 1e-6f) ? (n / nL) : glm::vec3(0.0f, 1.0f, 0.0f);
				for (int c = 0; c < cols; c++) {
					float f0 = (float)c / (float)cols;
					float f1 = (float)(c + 1) / (float)cols;
					glm::vec3 p00 = glm::mix(b0, b1, f0);
					glm::vec3 p10 = glm::mix(b0, b1, f1);
					addTriangle(p00, p10, apex, n, n, n,
								glm::vec2(f0, v0), glm::vec2(f1, v0), glm::vec2(0.5f * (f0 + f1), 1.0f));
				}
			}
			else {
				glm::vec3 u0p = dir0 * rad1 + glm::vec3(0.0f, t1, 0.0f);
				glm::vec3 u1p = dir1 * rad1 + glm::vec3(0.0f, t1, 0.0f);
				glm::vec3 n = glm::cross(b1 - b0, u1p - b0);
				float nL = glm::length(n);
				n = (nL > 1e-6f) ? (n / nL) : glm::vec3(0.0f, 1.0f, 0.0f);
				for (int c = 0; c < cols; c++) {
					float f0 = (float)c / (float)cols;
					float f1 = (float)(c + 1) / (float)cols;
					glm::vec3 p00 = glm::mix(b0, b1, f0);
					glm::vec3 p10 = glm::mix(b0, b1, f1);
					glm::vec3 p01 = glm::mix(u0p, u1p, f0);
					glm::vec3 p11 = glm::mix(u0p, u1p, f1);
					addTriangle(p00, p10, p11, n, n, n,
								glm::vec2(f0, v0), glm::vec2(f1, v0), glm::vec2(f1, v1));
					addTriangle(p00, p11, p01, n, n, n,
								glm::vec2(f0, v0), glm::vec2(f1, v1), glm::vec2(f0, v1));
				}
			}
		}

		// 底面实心封底（仰望屋檐时无穿帮）
		float rBase = rFrac(0.0f);
		glm::vec3 base0 = dir0 * rBase;
		glm::vec3 base1 = dir1 * rBase;
		addTriangle(glm::vec3(0.0f), base1, base0, down, down, down,
					glm::vec2(0.5f, 0.5f), glm::vec2(0.5f + 0.45f * dir1.x, 0.5f - 0.45f * dir1.z),
					glm::vec2(0.5f + 0.45f * dir0.x, 0.5f - 0.45f * dir0.z));
	}
}

// =====================================================================
// 写实雕塑化网格 23B：看台前斜坡通道入口箱（对照《高塔素材.jpg》下部斜壁）
//   - x ∈ [-0.5, 0.5], z ∈ [0.0, 1.0] 朝球场前探，y 从前壁 0.52 斜升至 1.00
// =====================================================================
void TriMesh::generateTowerStairChute()
{
	positions.clear(); normals.clear(); texcoords.clear();
	const float w = 0.50f, t = 0.09f;
	const float yFront = 0.52f, yBack = 1.00f;

	auto addChuteWall = [&](const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d,
							const glm::vec2& ta, const glm::vec2& tb, const glm::vec2& tc, const glm::vec2& td) {
		glm::vec3 n = glm::cross(b - a, c - a);
		float nL = glm::length(n);
		n = (nL > 1e-6f) ? (n / nL) : glm::vec3(0.0f, 1.0f, 0.0f);
		addTriangle(a, b, c, n, n, n, ta, tb, tc);
		addTriangle(a, c, d, n, n, n, ta, tc, td);
	};

	// 双侧梯形斜壁（按真实世界比例平面投影 UV，彻底消除对角斜切纹理变形）
	for (int s = -1; s <= 1; s += 2) {
		float xo = s * w;
		float xi = s * (w - t);
		if (s > 0) {
			addChuteWall(glm::vec3(xo, 0, 0), glm::vec3(xo, 0, 1), glm::vec3(xo, yFront, 1), glm::vec3(xo, yBack, 0),
						 glm::vec2(0.0f, 0.0f), glm::vec2(0.5f, 0.0f), glm::vec2(0.5f, yFront * 0.75f), glm::vec2(0.0f, yBack * 0.75f));
			addChuteWall(glm::vec3(xi, 0, 1), glm::vec3(xi, 0, 0), glm::vec3(xi, yBack, 0), glm::vec3(xi, yFront, 1),
						 glm::vec2(0.5f, 0.0f), glm::vec2(0.0f, 0.0f), glm::vec2(0.0f, yBack * 0.75f), glm::vec2(0.5f, yFront * 0.75f));
			addQuadFlat(glm::vec3(xi, yBack, 0), glm::vec3(xo, yBack, 0), glm::vec3(xo, yFront, 1), glm::vec3(xi, yFront, 1), 0.1f, 0.5f);
		}
		else {
			addChuteWall(glm::vec3(xo, 0, 1), glm::vec3(xo, 0, 0), glm::vec3(xo, yBack, 0), glm::vec3(xo, yFront, 1),
						 glm::vec2(0.5f, 0.0f), glm::vec2(0.0f, 0.0f), glm::vec2(0.0f, yBack * 0.75f), glm::vec2(0.5f, yFront * 0.75f));
			addChuteWall(glm::vec3(xi, 0, 0), glm::vec3(xi, 0, 1), glm::vec3(xi, yFront, 1), glm::vec3(xi, yBack, 0),
						 glm::vec2(0.0f, 0.0f), glm::vec2(0.5f, 0.0f), glm::vec2(0.5f, yFront * 0.75f), glm::vec2(0.0f, yBack * 0.75f));
			addQuadFlat(glm::vec3(xo, yBack, 0), glm::vec3(xi, yBack, 0), glm::vec3(xi, yFront, 1), glm::vec3(xo, yFront, 1), 0.1f, 0.5f);
		}
	}
	// 封闭式梯道斜底板（防止下方大看台阶梯透入通道内部穿模）
	addQuadFlat(glm::vec3(-w + t, 0.10f, 1.0f), glm::vec3(w - t, 0.10f, 1.0f),
				glm::vec3(w - t, 0.58f, 0.0f), glm::vec3(-w + t, 0.58f, 0.0f), 0.5f, 0.5f);

	// 前挡护墙 (z = 1.0)
	addQuadFlat(glm::vec3(-w, 0, 1), glm::vec3(w, 0, 1), glm::vec3(w, yFront, 1), glm::vec3(-w, yFront, 1), 0.5f, 0.5f);
	addQuadFlat(glm::vec3(w - t, 0, 0.92f), glm::vec3(-w + t, 0, 0.92f), glm::vec3(-w + t, yFront, 0.92f), glm::vec3(w - t, yFront, 0.92f), 0.5f, 0.5f);
	addQuadFlat(glm::vec3(-w, yFront, 1), glm::vec3(w, yFront, 1), glm::vec3(w, yFront, 0.92f), glm::vec3(-w, yFront, 0.92f), 0.5f, 0.1f);
}

// =====================================================================
// 写实雕塑化网格 23C：C 型开口塔顶观赛亭体（对照用户第二张图：去掉上部斜切面板，直通顶部平檐）
//   - 后脊实体墙 z ∈ [-0.50, -0.22]，+Z 面向球场完全大敞口，两侧下段呈斜升栏壁，内留充足看台阶梯空间
// =====================================================================
void TriMesh::generateTowerOpenMouthBox()
{
	positions.clear(); normals.clear(); texcoords.clear();
	const float xO = 0.50f, xI = 0.42f;
	const float zBk = -0.50f, zSp = -0.22f, zFr = 0.50f, zHood = 0.56f;
	const float yFrLip = 0.06f, ySpLow = 0.34f, yCeilBot = 0.95f;

	auto addTexturedWall = [&](const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d,
							   const glm::vec2& ta, const glm::vec2& tb, const glm::vec2& tc, const glm::vec2& td) {
		glm::vec3 n = glm::cross(b - a, c - a);
		float nL = glm::length(n);
		n = (nL > 1e-6f) ? (n / nL) : glm::vec3(0, 1, 0);
		addTriangle(a, b, c, n, n, n, ta, tb, tc);
		addTriangle(a, c, d, n, n, n, ta, tc, td);
	};

	// 1. 后脊实心柱墙 (z ∈ [-0.50, -0.22], y ∈ [0, 1])
	addTexturedWall(glm::vec3( xO, 0, zBk), glm::vec3(-xO, 0, zBk), glm::vec3(-xO, 1, zBk), glm::vec3( xO, 1, zBk),
					glm::vec2(0, 0), glm::vec2(1, 0), glm::vec2(1, 1), glm::vec2(0, 1));
	addTexturedWall(glm::vec3(-xO, 0, zSp), glm::vec3( xO, 0, zSp), glm::vec3( xO, 1, zSp), glm::vec3(-xO, 1, zSp),
					glm::vec2(0, 0), glm::vec2(1, 0), glm::vec2(1, 1), glm::vec2(0, 1));
	addTexturedWall(glm::vec3( xO, 0, zSp), glm::vec3( xO, 0, zBk), glm::vec3( xO, 1, zBk), glm::vec3( xO, 1, zSp),
					glm::vec2(0.28f, 0), glm::vec2(0, 0), glm::vec2(0, 1), glm::vec2(0.28f, 1));
	addTexturedWall(glm::vec3(-xO, 0, zBk), glm::vec3(-xO, 0, zSp), glm::vec3(-xO, 1, zSp), glm::vec3(-xO, 1, zBk),
					glm::vec2(0, 0), glm::vec2(0.28f, 0), glm::vec2(0.28f, 1), glm::vec2(0, 1));

	// 2. 底台板与前端低矮围槛 (y ∈ [0, 0.06], z = +0.50)
	addQuadFlat(glm::vec3(-xO, 0, zFr), glm::vec3(xO, 0, zFr), glm::vec3(xO, yFrLip, zFr), glm::vec3(-xO, yFrLip, zFr), 1.0f, 0.1f);
	addQuadFlat(glm::vec3(-xO, 0, zSp), glm::vec3(xO, 0, zSp), glm::vec3(xO, 0, zFr), glm::vec3(-xO, 0, zFr), 1.0f, 0.7f);
	addQuadFlat(glm::vec3(-xI, 0, zSp), glm::vec3(xI, 0, zSp), glm::vec3(xI, 0.02f, zFr), glm::vec3(-xI, 0.02f, zFr), 1.0f, 0.7f);

	// 3. 左右双侧斜边护墙（无上方斜切三角面板，全敞开直抵顶部花边屋檐！）
	for (int s = -1; s <= 1; s += 2) {
		float xo = s * xO;
		float xi = s * xI;
		if (s > 0) {
			addTexturedWall(glm::vec3(xo, 0, zSp), glm::vec3(xo, 0, zFr), glm::vec3(xo, yFrLip, zFr), glm::vec3(xo, ySpLow, zSp),
							glm::vec2(0.28f, 0), glm::vec2(1, 0), glm::vec2(1, yFrLip), glm::vec2(0.28f, ySpLow));
			addTexturedWall(glm::vec3(xi, 0, zFr), glm::vec3(xi, 0, zSp), glm::vec3(xi, ySpLow, zSp), glm::vec3(xi, yFrLip, zFr),
							glm::vec2(1, 0), glm::vec2(0.28f, 0), glm::vec2(0.28f, ySpLow), glm::vec2(1, yFrLip));
			addQuadFlat(glm::vec3(xi, ySpLow, zSp), glm::vec3(xo, ySpLow, zSp), glm::vec3(xo, yFrLip, zFr), glm::vec3(xi, yFrLip, zFr), 0.1f, 0.7f);
		}
		else {
			addTexturedWall(glm::vec3(xo, 0, zFr), glm::vec3(xo, 0, zSp), glm::vec3(xo, ySpLow, zSp), glm::vec3(xo, yFrLip, zFr),
							glm::vec2(1, 0), glm::vec2(0.28f, 0), glm::vec2(0.28f, ySpLow), glm::vec2(1, yFrLip));
			addTexturedWall(glm::vec3(xi, 0, zSp), glm::vec3(xi, 0, zFr), glm::vec3(xi, yFrLip, zFr), glm::vec3(xi, ySpLow, zSp),
							glm::vec2(0.28f, 0), glm::vec2(1, 0), glm::vec2(1, yFrLip), glm::vec2(0.28f, ySpLow));
			addQuadFlat(glm::vec3(xo, ySpLow, zSp), glm::vec3(xi, ySpLow, zSp), glm::vec3(xi, yFrLip, zFr), glm::vec3(xo, yFrLip, zFr), 0.1f, 0.7f);
		}
	}

	// 4. 顶部水平挑檐天蓬封顶（平直收口于波浪花边之后，无向内斜面遮挡！）
	addQuadFlat(glm::vec3(xO, yCeilBot, zSp), glm::vec3(-xO, yCeilBot, zSp), glm::vec3(-xO, yCeilBot, zHood), glm::vec3(xO, yCeilBot, zHood), 1.0f, 0.8f);
	addQuadFlat(glm::vec3(-xO, yCeilBot, zHood), glm::vec3(xO, yCeilBot, zHood), glm::vec3(xO, 1, zHood), glm::vec3(-xO, 1, zHood), 1.0f, 0.08f);
	addQuadFlat(glm::vec3(-xO, yCeilBot, zSp), glm::vec3(-xO, yCeilBot, zHood), glm::vec3(-xO, 1, zHood), glm::vec3(-xO, 1, zSp), 0.8f, 0.08f);
	addQuadFlat(glm::vec3(xO, yCeilBot, zHood), glm::vec3(xO, yCeilBot, zSp), glm::vec3(xO, 1, zSp), glm::vec3(xO, 1, zHood), 0.8f, 0.08f);
	addQuadFlat(glm::vec3(-xO, 1, zBk), glm::vec3(-xO, 1, zHood), glm::vec3(xO, 1, zHood), glm::vec3(xO, 1, zBk), 1.0f, 1.0f);
}

// =====================================================================
// 写实雕塑化网格 23D：屋檐环绕波浪花边帷幔裙边（还原《高塔素材.jpg》齿状花边）
// =====================================================================
void TriMesh::generateTowerValance(int tabsPerSide)
{
	positions.clear(); normals.clear(); texcoords.clear();
	if (tabsPerSide < 2) tabsPerSide = 6;
	const float xMin = -0.50f, xMax = 0.50f, zMin = -0.50f, zMax = 0.50f;
	const float bandH = 0.18f, tabH = 0.44f, thick = 0.014f;

	auto addSide = [&](const glm::vec3& pA, const glm::vec3& pB, const glm::vec3& outN, bool flipU) {
		glm::vec3 tang = pB - pA;
		float len = glm::length(tang);
		tang /= len;
		auto mapU = [&](float f) -> float {
			return flipU ? (1.0f - f) : f;
		};
		auto mapV = [&](float yNorm) -> float {
			return 0.01f + 0.17f * yNorm;
		};
		for (int i = 0; i < tabsPerSide; i++) {
			float u0 = (float)i / (float)tabsPerSide;
			float u1 = (float)(i + 1) / (float)tabsPerSide;
			float um = 0.5f * (u0 + u1);
			float ul = u0 + 0.16f * (u1 - u0);
			float ur = u1 - 0.16f * (u1 - u0);

			float tu0 = mapU(u0), tu1 = mapU(u1), tum = mapU(um), tul = mapU(ul), tur = mapU(ur);
			float tvTop = mapV(1.0f), tvMid = mapV(0.60f), tvShoulder = mapV(0.15f), tvTip = mapV(0.0f);

			glm::vec3 q0 = pA + tang * (len * u0), q1 = pA + tang * (len * u1);
			glm::vec3 ql = pA + tang * (len * ul), qr = pA + tang * (len * ur);
			glm::vec3 qm = pA + tang * (len * um);

			for (int s = -1; s <= 1; s += 2) {
				glm::vec3 off = outN * (s * thick * 0.5f);
				glm::vec3 n   = outN * (float)s;
				glm::vec3 a = q0 + off, b = q1 + off;
				glm::vec3 c = q1 + off - glm::vec3(0, bandH, 0), d = q0 + off - glm::vec3(0, bandH, 0);
				glm::vec3 tl = ql + off - glm::vec3(0, tabH * 0.85f, 0);
				glm::vec3 tr = qr + off - glm::vec3(0, tabH * 0.85f, 0);
				glm::vec3 tm = qm + off - glm::vec3(0, tabH, 0);
				if (s > 0) {
					addTriangle(a, d, c, n, n, n, glm::vec2(tu0, tvTop), glm::vec2(tu0, tvMid), glm::vec2(tu1, tvMid));
					addTriangle(a, c, b, n, n, n, glm::vec2(tu0, tvTop), glm::vec2(tu1, tvMid), glm::vec2(tu1, tvTop));
					addTriangle(d, tl, tm, n, n, n, glm::vec2(tu0, tvMid), glm::vec2(tul, tvShoulder), glm::vec2(tum, tvTip));
					addTriangle(d, tm, tr, n, n, n, glm::vec2(tu0, tvMid), glm::vec2(tum, tvTip), glm::vec2(tur, tvShoulder));
					addTriangle(d, tr, c,  n, n, n, glm::vec2(tu0, tvMid), glm::vec2(tur, tvShoulder), glm::vec2(tu1, tvMid));
				}
				else {
					addTriangle(a, c, d, n, n, n, glm::vec2(tu0, tvTop), glm::vec2(tu1, tvMid), glm::vec2(tu0, tvMid));
					addTriangle(a, b, c, n, n, n, glm::vec2(tu0, tvTop), glm::vec2(tu1, tvTop), glm::vec2(tu1, tvMid));
					addTriangle(d, tm, tl, n, n, n, glm::vec2(tu0, tvMid), glm::vec2(tum, tvTip), glm::vec2(tul, tvShoulder));
					addTriangle(d, tr, tm, n, n, n, glm::vec2(tu0, tvMid), glm::vec2(tur, tvShoulder), glm::vec2(tum, tvTip));
					addTriangle(d, c, tr,  n, n, n, glm::vec2(tu0, tvMid), glm::vec2(tu1, tvMid), glm::vec2(tur, tvShoulder));
				}
			}
		}
	};

	addSide(glm::vec3(xMin, 0, zMax), glm::vec3(xMax, 0, zMax), glm::vec3( 0, 0,  1), false);
	addSide(glm::vec3(xMax, 0, zMax), glm::vec3(xMax, 0, zMin), glm::vec3( 1, 0,  0), true);
	addSide(glm::vec3(xMax, 0, zMin), glm::vec3(xMin, 0, zMin), glm::vec3( 0, 0, -1), false);
	addSide(glm::vec3(xMin, 0, zMin), glm::vec3(xMin, 0, zMax), glm::vec3(-1, 0,  0), true);
}

// =====================================================================
// 写实雕塑化网格 24：中世纪霍格沃茨锻铁火把篮/火笼（y ∈ [0, 1]）
//   - 下端锻铁箍座 + 外张槽纹火碗 + 6 根弧形铁爪笼条 + 上端固定铁箍环
// =====================================================================
void TriMesh::generateTorchCup()
{
	positions.clear(); normals.clear(); texcoords.clear();
	const int slices = 18;

	// 1. 底部锻铁套筒与外张火把碗轮廓
	const int profN = 8;
	const float profY[profN] = { 0.00f, 0.14f, 0.22f, 0.34f, 0.48f, 0.56f, 0.56f, 0.30f };
	const float profR[profN] = { 0.18f, 0.22f, 0.20f, 0.34f, 0.54f, 0.58f, 0.48f, 0.18f };

	for (int i = 0; i < profN - 1; i++) {
		float y0 = profY[i], y1 = profY[i + 1];
		float r0 = profR[i], r1 = profR[i + 1];
		for (int j = 0; j < slices; j++) {
			float u0 = (float)j / (float)slices, u1 = (float)(j + 1) / (float)slices;
			float a0 = 2.0f * (float)M_PI * u0, a1 = 2.0f * (float)M_PI * u1;
			float s0 = 1.0f + 0.06f * cosf(a0 * 6.0f) * ((i >= 2 && i <= 5) ? 1.0f : 0.0f);
			float s1 = 1.0f + 0.06f * cosf(a1 * 6.0f) * ((i >= 2 && i <= 5) ? 1.0f : 0.0f);
			glm::vec3 d0(cosf(a0), 0.0f, -sinf(a0));
			glm::vec3 d1(cosf(a1), 0.0f, -sinf(a1));
			glm::vec3 p00 = d0 * (r0 * s0) + glm::vec3(0.0f, y0, 0.0f);
			glm::vec3 p10 = d1 * (r0 * s1) + glm::vec3(0.0f, y0, 0.0f);
			glm::vec3 p01 = d0 * (r1 * s0) + glm::vec3(0.0f, y1, 0.0f);
			glm::vec3 p11 = d1 * (r1 * s1) + glm::vec3(0.0f, y1, 0.0f);
			glm::vec3 n = glm::cross(p10 - p00, p11 - p00);
			float nL = glm::length(n);
			n = (nL > 1e-6f) ? (n / nL) : glm::vec3(0.0f, 1.0f, 0.0f);
			addTriangle(p00, p10, p11, n, n, n, glm::vec2(u0, y0), glm::vec2(u1, y0), glm::vec2(u1, y1));
			addTriangle(p00, p11, p01, n, n, n, glm::vec2(u0, y0), glm::vec2(u1, y1), glm::vec2(u0, y1));
		}
	}

	// 2. 6 根弧形外张内收锻铁火笼筋条（y ∈ [0.46, 1.00]）
	const int prongs = 6;
	const int pSegs = 5;
	for (int p = 0; p < prongs; p++) {
		float ang = 2.0f * (float)M_PI * p / (float)prongs;
		glm::vec3 rad(cosf(ang), 0.0f, -sinf(ang));
		glm::vec3 tan(-sinf(ang), 0.0f, -cosf(ang));
		for (int k = 0; k < pSegs; k++) {
			float f0 = (float)k / (float)pSegs, f1 = (float)(k + 1) / (float)pSegs;
			float y0 = 0.46f + f0 * 0.54f, y1 = 0.46f + f1 * 0.54f;
			float rr0 = 0.53f + 0.11f * sinf(f0 * (float)M_PI) - 0.06f * f0 * f0;
			float rr1 = 0.53f + 0.11f * sinf(f1 * (float)M_PI) - 0.06f * f1 * f1;
			float hw0 = 0.042f * (1.0f - 0.35f * f0);
			float hw1 = 0.042f * (1.0f - 0.35f * f1);
			float ht = 0.032f;

			glm::vec3 c0 = rad * rr0 + glm::vec3(0.0f, y0, 0.0f);
			glm::vec3 c1 = rad * rr1 + glm::vec3(0.0f, y1, 0.0f);

			glm::vec3 o00 = c0 + rad * ht - tan * hw0, o10 = c0 + rad * ht + tan * hw0;
			glm::vec3 o01 = c1 + rad * ht - tan * hw1, o11 = c1 + rad * ht + tan * hw1;
			glm::vec3 i00 = c0 - rad * ht - tan * hw0, i10 = c0 - rad * ht + tan * hw0;
			glm::vec3 i01 = c1 - rad * ht - tan * hw1, i11 = c1 - rad * ht + tan * hw1;

			addQuadFlat(o00, o10, o11, o01);
			addQuadFlat(i10, i00, i01, i11);
			addQuadFlat(i00, o00, o01, i01);
			addQuadFlat(o10, i10, i11, o11);
		}
	}

	// 3. 顶部锻铁束火围箍（y ∈ [0.81, 0.87], r = 0.57..0.62）
	const int ringSides = 18;
	const float yLo = 0.81f, yHi = 0.87f, rIn = 0.55f, rOut = 0.62f;
	for (int j = 0; j < ringSides; j++) {
		float a0 = 2.0f * (float)M_PI * j / (float)ringSides;
		float a1 = 2.0f * (float)M_PI * (j + 1) / (float)ringSides;
		glm::vec3 d0(cosf(a0), 0.0f, -sinf(a0)), d1(cosf(a1), 0.0f, -sinf(a1));
		glm::vec3 ob0 = d0 * rOut + glm::vec3(0.0f, yLo, 0.0f), ob1 = d1 * rOut + glm::vec3(0.0f, yLo, 0.0f);
		glm::vec3 ot0 = d0 * rOut + glm::vec3(0.0f, yHi, 0.0f), ot1 = d1 * rOut + glm::vec3(0.0f, yHi, 0.0f);
		glm::vec3 ib0 = d0 * rIn  + glm::vec3(0.0f, yLo, 0.0f), ib1 = d1 * rIn  + glm::vec3(0.0f, yLo, 0.0f);
		glm::vec3 it0 = d0 * rIn  + glm::vec3(0.0f, yHi, 0.0f), it1 = d1 * rIn  + glm::vec3(0.0f, yHi, 0.0f);
		addQuadFlat(ob0, ob1, ot1, ot0);
		addQuadFlat(ib1, ib0, it0, it1);
		addQuadFlat(ot0, ot1, it1, it0);
		addQuadFlat(ib0, ib1, ob1, ob0);
	}
}

// =====================================================================
// 写实雕塑化网格 25：多火舌立体雕塑火焰簇（y ∈ [0, 1], uv.y ∈ [0, 1]）
//   - 由中央主焰体 + 4 股环绕舔舐侧焰构成，配合顶点跃动与片元黑体湍流噪波呈现真实活火
// =====================================================================
void TriMesh::generateTorchFlame()
{
	positions.clear(); normals.clear(); texcoords.clear();

	auto addFlameLobe = [&](float baseAng, float radOff, float leanX, float leanZ,
							float hScale, float rScale, float yStart, float twistPhase) {
		const int stacks = 14;
		const int slices = 16;

		auto pt = [&](float v, float a) -> glm::vec3 {
			// 饱满火腹位于 v≈0.22，向上收细成灵动 S 形火舌尖端
			float belly = powf(sinf(powf(v, 0.72f) * (float)M_PI), 0.78f);
			float flute = 1.0f + 0.16f * sinf(4.0f * a + v * 3.4f + twistPhase)
							   + 0.09f * cosf(3.0f * a - v * 2.2f);
			float r = rScale * belly * flute * (1.0f - 0.15f * v);
			float swayX = leanX * sinf(v * (float)M_PI * 0.92f) + 0.045f * rScale * sinf(v * 5.2f + twistPhase);
			float swayZ = leanZ * sinf(v * (float)M_PI * 0.92f) + 0.040f * rScale * cosf(v * 4.6f + twistPhase);
			float y = yStart + v * hScale;
			float cx = cosf(baseAng) * radOff * (1.0f - 0.55f * v) + swayX;
			float cz = -sinf(baseAng) * radOff * (1.0f - 0.55f * v) + swayZ;
			return glm::vec3(cx + cosf(a) * r, y, cz - sinf(a) * r);
		};

		for (int i = 0; i < stacks; i++) {
			float v0 = (float)i / (float)stacks, v1 = (float)(i + 1) / (float)stacks;
			for (int j = 0; j < slices; j++) {
				float u0 = (float)j / (float)slices, u1 = (float)(j + 1) / (float)slices;
				float a0 = 2.0f * (float)M_PI * u0, a1 = 2.0f * (float)M_PI * u1;

				auto calcN = [&](float v, float a) {
					float vc = glm::clamp(v, 0.02f, 0.98f);
					glm::vec3 dv = pt(glm::min(vc + 0.03f, 0.995f), a) - pt(glm::max(vc - 0.03f, 0.005f), a);
					glm::vec3 da = pt(vc, a + 0.05f) - pt(vc, a - 0.05f);
					glm::vec3 n = glm::cross(da, dv);
					float nL = glm::length(n);
					return (nL > 1e-6f) ? (n / nL) : glm::vec3(cosf(a), 0.3f, -sinf(a));
				};

				glm::vec3 p00 = pt(v0, a0), p10 = pt(v0, a1);
				glm::vec3 p01 = pt(v1, a0), p11 = pt(v1, a1);
				glm::vec3 n00 = calcN(v0, a0), n10 = calcN(v0, a1);
				glm::vec3 n01 = calcN(v1, a0), n11 = calcN(v1, a1);

				float h0 = glm::clamp(yStart + v0 * hScale, 0.0f, 1.0f);
				float h1 = glm::clamp(yStart + v1 * hScale, 0.0f, 1.0f);
				addTriangle(p00, p10, p11, n00, n10, n11, glm::vec2(u0, h0), glm::vec2(u1, h0), glm::vec2(u1, h1));
				addTriangle(p00, p11, p01, n00, n11, n01, glm::vec2(u0, h0), glm::vec2(u1, h1), glm::vec2(u0, h1));
			}
		}
	};

	// 中央主烈焰核心舌
	addFlameLobe(0.0f, 0.0f, 0.03f, -0.02f, 1.00f, 0.42f, 0.00f, 0.4f);
	// 4 股错落攀升的外围跃动火舌
	addFlameLobe(0.35f, 0.16f,  0.10f,  0.05f, 0.64f, 0.22f, 0.04f, 1.7f);
	addFlameLobe(1.90f, 0.15f, -0.06f,  0.11f, 0.78f, 0.24f, 0.06f, 3.1f);
	addFlameLobe(3.55f, 0.17f, -0.11f, -0.05f, 0.84f, 0.23f, 0.05f, 4.5f);
	addFlameLobe(5.10f, 0.15f,  0.07f, -0.10f, 0.70f, 0.21f, 0.07f, 5.8f);
}

// =====================================================================
// 上传 GPU：使用固定 layout(location = 0/1/2)，主着色器与阴影着色器共享同一 VAO
// =====================================================================
void TriMesh::appendTransformed(const TriMesh& src, const glm::mat4& model, const glm::vec2& uvScale)
{
	if (src.positions.empty()) return;
	glm::mat3 nMat = glm::transpose(glm::inverse(glm::mat3(model)));
	if (src.indices.empty()) {
		size_t n = src.positions.size();
		positions.reserve(positions.size() + n);
		normals.reserve(normals.size() + n);
		texcoords.reserve(texcoords.size() + n);
		for (size_t i = 0; i < n; i++) {
			glm::vec3 wp = glm::vec3(model * glm::vec4(src.positions[i], 1.0f));
			glm::vec3 wn = nMat * src.normals[i];
			float len = glm::length(wn);
			wn = (len > 1e-6f) ? (wn / len) : glm::vec3(0.0f, 1.0f, 0.0f);
			positions.push_back(wp);
			normals.push_back(wn);
			texcoords.push_back(src.texcoords[i] * uvScale);
		}
	}
	else {
		size_t n = src.indices.size();
		positions.reserve(positions.size() + n);
		normals.reserve(normals.size() + n);
		texcoords.reserve(texcoords.size() + n);
		for (size_t i = 0; i < n; i++) {
			unsigned int idx = src.indices[i];
			glm::vec3 wp = glm::vec3(model * glm::vec4(src.positions[idx], 1.0f));
			glm::vec3 wn = nMat * src.normals[idx];
			float len = glm::length(wn);
			wn = (len > 1e-6f) ? (wn / len) : glm::vec3(0.0f, 1.0f, 0.0f);
			positions.push_back(wp);
			normals.push_back(wn);
			texcoords.push_back(src.texcoords[idx] * uvScale);
		}
	}
}

void TriMesh::upload()
{
	size_t n = positions.size();
	if (n == 0) return;
	glGenVertexArrays(1, &vao);
	glBindVertexArray(vao);

	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	size_t sizeP = n * sizeof(glm::vec3), sizeN = n * sizeof(glm::vec3), sizeT = n * sizeof(glm::vec2);
	glBufferData(GL_ARRAY_BUFFER, sizeP + sizeN + sizeT, NULL, GL_STATIC_DRAW);
	glBufferSubData(GL_ARRAY_BUFFER, 0, sizeP, positions.data());
	glBufferSubData(GL_ARRAY_BUFFER, sizeP, sizeN, normals.data());
	glBufferSubData(GL_ARRAY_BUFFER, sizeP + sizeN, sizeT, texcoords.data());

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET(0));

	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET(sizeP));

	glEnableVertexAttribArray(2);
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET(sizeP + sizeN));

	glBindVertexArray(0);
}

bool TriMesh::loadSkinnedMesh(const char* path)
{
	cleanData();
	std::ifstream in(path, std::ios::binary);
	if (!in.is_open()) {
		std::cerr << "[骨骼网格] 无法打开文件: " << path << std::endl;
		return false;
	}
	char magic[4] = { 0 };
	in.read(magic, 4);
	if (magic[0] != 'S' || magic[1] != 'K' || magic[2] != 'M' || magic[3] != '1') {
		std::cerr << "[骨骼网格] 文件头格式错误: " << path << std::endl;
		return false;
	}

	uint32_t numBones = 0, numVerts = 0, numIdx = 0;
	in.read(reinterpret_cast<char*>(&numBones), 4);
	in.read(reinterpret_cast<char*>(&numVerts), 4);
	in.read(reinterpret_cast<char*>(&numIdx), 4);

	bones.resize(numBones);
	for (uint32_t i = 0; i < numBones; i++) {
		int32_t parent = -1;
		float h[3], t[3];
		in.read(reinterpret_cast<char*>(&parent), 4);
		in.read(reinterpret_cast<char*>(h), 12);
		in.read(reinterpret_cast<char*>(t), 12);
		bones[i].parent   = parent;
		bones[i].restHead = glm::vec3(h[0], h[1], h[2]);
		bones[i].restTail = glm::vec3(t[0], t[1], t[2]);
	}

	struct SkinnedVertex {
		float   p[3];
		float   n[3];
		float   uv[2];
		int32_t id[4];
		float   w[4];
	};
	static_assert(sizeof(SkinnedVertex) == 64, "SkinnedVertex must be 64 bytes");

	std::vector<SkinnedVertex> verts(numVerts);
	in.read(reinterpret_cast<char*>(verts.data()), (std::streamsize)numVerts * (std::streamsize)sizeof(SkinnedVertex));

	std::vector<unsigned int> idxBuf(numIdx);
	in.read(reinterpret_cast<char*>(idxBuf.data()), (std::streamsize)numIdx * (std::streamsize)sizeof(uint32_t));
	if (!in) {
		std::cerr << "[骨骼网格] 读取数据不完整: " << path << std::endl;
		cleanData();
		return false;
	}

	glGenVertexArrays(1, &vao);
	glBindVertexArray(vao);

	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(verts.size() * sizeof(SkinnedVertex)), verts.data(), GL_STATIC_DRAW);

	const GLsizei stride = (GLsizei)sizeof(SkinnedVertex);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, BUFFER_OFFSET(0));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, BUFFER_OFFSET(12));
	glEnableVertexAttribArray(2);
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, BUFFER_OFFSET(24));
	glEnableVertexAttribArray(3);
	glVertexAttribIPointer(3, 4, GL_INT, stride, BUFFER_OFFSET(32));
	glEnableVertexAttribArray(4);
	glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, stride, BUFFER_OFFSET(48));

	glGenBuffers(1, &ebo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(idxBuf.size() * sizeof(unsigned int)), idxBuf.data(), GL_STATIC_DRAW);

	glBindVertexArray(0);
	indexCount  = (int)numIdx;
	hasSkinning = true;

	std::cout << "[骨骼网格] 已加载(64B交错VBO): " << path << " (" << numVerts << " 顶点, "
			  << (numIdx / 3) << " 三角面, " << numBones << " 骨骼)" << std::endl;
	return true;
}

void TriMesh::draw() const
{
	glBindVertexArray(vao);
	if (ebo != 0) {
		glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
	}
	else {
		glDrawArrays(GL_TRIANGLES, 0, (GLsizei)positions.size());
	}
	glBindVertexArray(0);
}

void TriMesh::cleanData()
{
	if (ebo) glDeleteBuffers(1, &ebo);
	if (vbo) glDeleteBuffers(1, &vbo);
	if (vao) glDeleteVertexArrays(1, &vao);
	vao = vbo = ebo = 0;
	indexCount = 0;
	hasSkinning = false;
	positions.clear(); normals.clear(); texcoords.clear();
	boneIds.clear(); boneWeights.clear(); indices.clear(); bones.clear();
}
