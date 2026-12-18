#ifndef _SCENE_RENDERER_H_
#define _SCENE_RENDERER_H_

// =====================================================================
// SceneRenderer：电影级多 Pass PBR + Shadow Map + HDR 后处理渲染器
//   Pass 0: 2048x2048 实时方向光深度阴影贴图 (Shadow Map)
//   Pass 1: 全屏程序化大气天穹 + Cook-Torrance PBR 主场景 + 魔法火星粒子 -> HDR 浮点 FBO
//   Pass 2: 深度 SSAO + 多级 Mipmap HDR 泛光 Bloom + ACES 电影色调映射 + Gamma 2.2 -> 屏幕
// =====================================================================

#include "Angel.h"
#include "TriMesh.h"
#include <vector>
#include <cassert>

// 层级建模矩阵栈（沿用实验补充2设计）
class MatrixStack
{
public:
	void push(const glm::mat4& m) { stack.push_back(m); }
	glm::mat4 pop()
	{
		assert(!stack.empty());
		glm::mat4 m = stack.back();
		stack.pop_back();
		return m;
	}
private:
	std::vector<glm::mat4> stack;
};

// 表面类型标记（对应片元着色器中的写实微细节与老化效果）
enum SurfaceType {
	SURF_STANDARD = 0,	// 标准 PBR（木、金属、皮肤）
	SURF_TERRAIN  = 1,	// 苏格兰高地地形（坡度草石融合）
	SURF_STONE    = 2,	// 中世纪风化石砌（底部潮湿与颗粒）
	SURF_CASTLE   = 3,	// 远景霍格沃茨城堡（石砌 + 暖黄烛光拱窗）
	SURF_FOLIAGE  = 4,	// 苏格兰松针植被（斑驳明暗 + 透光）
	SURF_CLOTH    = 5,	// 羊毛长袍与厚重学院帷幔（织物纹 + 天鹅绒边缘光泽）
	SURF_WATER    = 6,	// 苏格兰黑湖动态波纹水面（菲涅耳天光反射 + 霍格沃茨城堡烛光倒影）
	SURF_PITCH    = 7,	// 魁地奇专业草坪（深浅剪草条纹 + 门柱泥地磨损 + 草叶微细节）
	SURF_WOOD     = 8,	// 深橡木横向木板墙与梁柱（木纹凹凸法线扰动 + 木缝加深）
	SURF_FLAME    = 9	// 中世纪火把立体黑体烈焰（顶点跃动 + 片元湍流黑体渐变 + 边缘火焰侵蚀）
};

// PBR 物理材质
struct Material
{
	glm::vec3   color;			// sRGB 基础反照率颜色
	float       roughness;		// 粗糙度 [0.06, 0.98]
	float       metallic;		// 金属度 [0, 1]
	GLuint      texture;		// 纹理 ID（0 表示无纹理）
	glm::vec2   uvScale;		// 纹理重复缩放
	glm::vec3   emissive;		// 线性 HDR 自发光（>1.0 将触发电影泛光 Bloom）
	SurfaceType surfaceType;	// 写实微细节类型
	bool        receiveShadow;	// 是否接收方向光阴影
	bool        isFlag;			// true = 顶点着色器启用温和随风飘动
	int         windMode;		// 0=静止 1=学院主旗 2=火把烈焰 3=小彩旗摆动 4=草叶微风 5=树冠枝叶轻颤

	Material(glm::vec3 c = glm::vec3(1.0f), float rough = 0.72f, float metal = 0.0f,
			 GLuint tex = 0, glm::vec2 uv = glm::vec2(1.0f), SurfaceType st = SURF_STANDARD)
		: color(c), roughness(rough), metallic(metal), texture(tex), uvScale(uv),
		  emissive(0.0f), surfaceType(st), receiveShadow(true), isFlag(false), windMode(0) {}
};

// 当前帧大气与光照状态
struct LightingState
{
	glm::vec3 sunDir;			// 指向夕阳或明月的单位方向向量
	glm::vec3 sunColor;			// 主光源 HDR 颜色
	glm::vec3 skyAmbient;		// 天顶半球环境光
	glm::vec3 groundAmbient;	// 地面反弹环境光
	bool      fireOn;
	glm::vec3 firePos[4];		// 四角主魔法火盆点光源位置（夜晚关闭侧边强光避免过曝）
	glm::vec3 fireColor;		// 火盆 HDR 光强
	glm::vec3 spellLightPos;	// 施法动态蓝白点光源位置
	glm::vec3 spellLightColor;	// 施法动态点光源 HDR 颜色（零向量表示关闭）
	glm::vec3 fogColor;			// 大气雾基色
	glm::vec3 fogSunColor;		// 太阳方向大气散射雾色
	float     fogDensity;
	float     exposure;			// ACES 曝光系数
	int       skyMode;			// 0=晴朗白昼 1=魔幻黄昏 2=璀璨星夜
};

// 静态几何合并批次（按材质签名合并后单次绘制，零 CPU 矩阵计算）
struct StaticBatch
{
	Material mat;
	TriMesh  mesh;
	bool     castShadow;
};

class SceneRenderer
{
public:
	SceneRenderer();

	void init(int width, int height);
	void resize(int width, int height);

	// 静态合批烘焙接口（在初始化期录制静态环境几何并合并上传）
	void beginStaticBake(std::vector<StaticBatch>& outBatches, TriMesh& outShadowMesh);
	void endStaticBake();
	bool isBakingStatic() const { return bakingStatic; }
	void drawStaticBatch(const StaticBatch& batch);
	void drawShadowMesh(const TriMesh& mesh);

	// Pass 0：实时阴影贴图渲染（支持静态阴影缓存 + 仅重绘动态阴影投射体，消除周期性卡顿）
	void renderStaticShadow(const LightingState& light, const TriMesh& staticShadowMesh);
	void copyStaticShadowToActive();
	void beginDynamicShadowPass();
	void beginShadowPass(const LightingState& light);
	void endShadowPass();

	// 视锥裁剪检测（球体包围盒与当前帧 6 个裁剪平面相交测试）
	bool isSphereVisible(const glm::vec3& center, float radius) const;
	int  getHdrWidth()  const { return hdrWidth; }
	int  getHdrHeight() const { return hdrHeight; }

	// Pass 1：开始 HDR 主场景渲染（先配置 PBR 主着色器，主场景绘制后再由 drawSky 利用 Early-Z 填充背景）
	void beginMainPass(const glm::mat4& view, const glm::mat4& proj, const glm::vec3& eye,
					   const LightingState& light, float time);
	void drawSky(const glm::mat4& view, const glm::mat4& proj, const glm::vec3& eye,
				 const LightingState& light, float time);

	// 绘制任意网格（自动适配阴影遍或 PBR 主渲染遍，支持骨骼蒙皮网格）
	void draw(const TriMesh& mesh, const glm::mat4& model, const Material& mat, bool castShadow = true);
	void drawSkinned(const TriMesh& mesh, const glm::mat4& model, const Material& mat,
					 const glm::mat4* boneMats, int boneCount, bool castShadow = true);

	// 在 HDR 帧缓冲中绘制漂浮魔法火星与光尘粒子
	void drawEmbers(const glm::mat4& view, const glm::mat4& proj, float time, bool isNight);

	// Pass 2：生成 HDR Mipmap，执行 SSAO + Bloom + ACES 色调映射并输出到屏幕
	void endMainAndPostProcess(float zNear, float zFar, float exposure);

	bool isShadowPass() const { return shadowPass; }
	void clean();

private:
	void createShadowFBO();
	void createHdrFBO(int w, int h);
	void createEmberParticles();

	// 着色器程序
	GLuint pbrProg, shadowProg, skyProg, postProg, emberProg;
	GLuint emptyVAO;		// 全屏三角形绘制用空 VAO

	// Shadow Map 资源 (2048x2048：含静态缓存层与当前动态层)
	GLuint shadowFBO, shadowDepthTex;
	GLuint staticShadowFBO, staticShadowDepthTex;
	glm::mat4 lightSpaceMatrix;
	bool shadowPass;
	glm::vec4 frustumPlanes[6];

	// 静态几何合并录制状态
	bool bakingStatic;
	std::vector<StaticBatch>* bakeTarget;
	TriMesh* bakeShadowTarget;

	// HDR 帧缓冲资源（fbWidth/fbHeight 为窗口原生像素，hdrWidth/hdrHeight 为核显自适应内部渲染分辨率）
	GLuint hdrFBO, hdrColorTex, hdrDepthTex;
	int fbWidth, fbHeight;
	int hdrWidth, hdrHeight;

	// 魔法火星/光尘粒子缓冲
	GLuint emberVAO, emberVBO;
	int emberCount;

	// Uniform 位置缓存与纹理状态
	GLuint boundTex;
	GLint pbrModelLoc, pbrNormalMatLoc, pbrViewLoc, pbrProjLoc, pbrLightSpaceLoc, pbrUvScaleLoc;
	GLint pbrMatColorLoc, pbrMatRoughLoc, pbrMatMetalLoc, pbrMatEmissiveLoc, pbrMatSurfLoc;
	GLint pbrUseTexLoc, pbrTexLoc, pbrShadowMapLoc, pbrRecvShadowLoc, pbrEyeLoc;
	GLint pbrSunDirLoc, pbrSunColLoc, pbrSkyAmbLoc, pbrGndAmbLoc;
	GLint pbrFireOnLoc, pbrFirePosLoc, pbrFireColLoc;
	GLint pbrSpellPosLoc, pbrSpellColLoc;
	GLint pbrFogColLoc, pbrFogSunLoc, pbrFogDensLoc, pbrSkyModeLoc, pbrTimeLoc, pbrIsFlagLoc;
	GLint pbrUseSkinLoc, pbrBonesLoc;

	GLint shModelLoc, shLightSpaceLoc, shUseSkinLoc, shBonesLoc;
	GLint skyInvVPLoc, skyEyeLoc, skySunDirLoc, skyTimeLoc, skyModeLoc;
	GLint postColorLoc, postDepthLoc, postNearLoc, postFarLoc, postExpLoc;
	GLint embViewLoc, embProjLoc, embTimeLoc, embNightLoc;
};

#endif
