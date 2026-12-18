#include "SceneRenderer.h"
#include <cmath>
#include <cstdlib>
#include <iostream>

static const int SHADOW_SIZE = 2048;

SceneRenderer::SceneRenderer()
	: pbrProg(0), shadowProg(0), skyProg(0), postProg(0), emberProg(0),
	  emptyVAO(0), shadowFBO(0), shadowDepthTex(0),
	  staticShadowFBO(0), staticShadowDepthTex(0), lightSpaceMatrix(1.0f),
	  shadowPass(false), bakingStatic(false), bakeTarget(NULL), bakeShadowTarget(NULL),
	  hdrFBO(0), hdrColorTex(0), hdrDepthTex(0),
	  fbWidth(1280), fbHeight(800), hdrWidth(1280), hdrHeight(800),
	  emberVAO(0), emberVBO(0), emberCount(0),
	  boundTex(0xFFFFFFFFu), pbrNormalMatLoc(-1)
{
	for (int i = 0; i < 6; i++) frustumPlanes[i] = glm::vec4(0.0f);
}

void SceneRenderer::init(int width, int height)
{
	fbWidth  = (width  > 0) ? width  : 1280;
	fbHeight = (height > 0) ? height : 800;

	pbrProg    = InitShader("shaders/vshader.glsl",        "shaders/fshader.glsl");
	shadowProg = InitShader("shaders/shadow_vshader.glsl", "shaders/shadow_fshader.glsl");
	skyProg    = InitShader("shaders/screen_vshader.glsl", "shaders/sky_fshader.glsl");
	postProg   = InitShader("shaders/screen_vshader.glsl", "shaders/post_fshader.glsl");
	emberProg  = InitShader("shaders/ember_vshader.glsl",  "shaders/ember_fshader.glsl");

	glGenVertexArrays(1, &emptyVAO);

	// 缓存 PBR 主着色器 uniform 位置
	pbrModelLoc      = glGetUniformLocation(pbrProg, "model");
	pbrNormalMatLoc  = glGetUniformLocation(pbrProg, "normalMatrix");
	pbrViewLoc       = glGetUniformLocation(pbrProg, "view");
	pbrProjLoc       = glGetUniformLocation(pbrProg, "projection");
	pbrLightSpaceLoc = glGetUniformLocation(pbrProg, "lightSpaceMatrix");
	pbrUvScaleLoc    = glGetUniformLocation(pbrProg, "uvScale");

	pbrMatColorLoc    = glGetUniformLocation(pbrProg, "material.color");
	pbrMatRoughLoc    = glGetUniformLocation(pbrProg, "material.roughness");
	pbrMatMetalLoc    = glGetUniformLocation(pbrProg, "material.metallic");
	pbrMatEmissiveLoc = glGetUniformLocation(pbrProg, "material.emissive");
	pbrMatSurfLoc     = glGetUniformLocation(pbrProg, "material.surfaceType");

	pbrUseTexLoc     = glGetUniformLocation(pbrProg, "useTexture");
	pbrTexLoc        = glGetUniformLocation(pbrProg, "texture1");
	pbrShadowMapLoc  = glGetUniformLocation(pbrProg, "shadowMap");
	pbrRecvShadowLoc = glGetUniformLocation(pbrProg, "receiveShadow");
	pbrEyeLoc        = glGetUniformLocation(pbrProg, "eye_position");

	pbrSunDirLoc  = glGetUniformLocation(pbrProg, "sunDir");
	pbrSunColLoc  = glGetUniformLocation(pbrProg, "sunColor");
	pbrSkyAmbLoc  = glGetUniformLocation(pbrProg, "skyAmbient");
	pbrGndAmbLoc  = glGetUniformLocation(pbrProg, "groundAmbient");
	pbrFireOnLoc   = glGetUniformLocation(pbrProg, "fireOn");
	pbrFirePosLoc  = glGetUniformLocation(pbrProg, "firePos");
	pbrFireColLoc  = glGetUniformLocation(pbrProg, "fireColor");
	pbrSpellPosLoc = glGetUniformLocation(pbrProg, "spellLightPos");
	pbrSpellColLoc = glGetUniformLocation(pbrProg, "spellLightColor");
	pbrFogColLoc  = glGetUniformLocation(pbrProg, "fogColor");
	pbrFogSunLoc  = glGetUniformLocation(pbrProg, "fogSunColor");
	pbrFogDensLoc = glGetUniformLocation(pbrProg, "fogDensity");
	pbrSkyModeLoc = glGetUniformLocation(pbrProg, "skyMode");
	pbrTimeLoc    = glGetUniformLocation(pbrProg, "uTime");
	pbrIsFlagLoc  = glGetUniformLocation(pbrProg, "isFlag");
	pbrUseSkinLoc = glGetUniformLocation(pbrProg, "useSkinning");
	pbrBonesLoc   = glGetUniformLocation(pbrProg, "boneMatrices");

	// 阴影、天空、后处理、粒子着色器 uniform 位置
	shModelLoc      = glGetUniformLocation(shadowProg, "model");
	shLightSpaceLoc = glGetUniformLocation(shadowProg, "lightSpaceMatrix");
	shUseSkinLoc    = glGetUniformLocation(shadowProg, "useSkinning");
	shBonesLoc      = glGetUniformLocation(shadowProg, "boneMatrices");

	skyInvVPLoc  = glGetUniformLocation(skyProg, "invVP");
	skyEyeLoc    = glGetUniformLocation(skyProg, "eye");
	skySunDirLoc = glGetUniformLocation(skyProg, "sunDir");
	skyTimeLoc   = glGetUniformLocation(skyProg, "time");
	skyModeLoc   = glGetUniformLocation(skyProg, "skyMode");

	postColorLoc = glGetUniformLocation(postProg, "sceneColor");
	postDepthLoc = glGetUniformLocation(postProg, "sceneDepth");
	postNearLoc  = glGetUniformLocation(postProg, "zNear");
	postFarLoc   = glGetUniformLocation(postProg, "zFar");
	postExpLoc   = glGetUniformLocation(postProg, "exposure");

	embViewLoc  = glGetUniformLocation(emberProg, "view");
	embProjLoc  = glGetUniformLocation(emberProg, "projection");
	embTimeLoc  = glGetUniformLocation(emberProg, "time");
	embNightLoc = glGetUniformLocation(emberProg, "isNight");

	createShadowFBO();
	createHdrFBO(fbWidth, fbHeight);
	createEmberParticles();
}

void SceneRenderer::createShadowFBO()
{
	auto initDepthTarget = [](GLuint& fbo, GLuint& depthTex) {
		glGenFramebuffers(1, &fbo);
		glGenTextures(1, &depthTex);
		glBindTexture(GL_TEXTURE_2D, depthTex);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, SHADOW_SIZE, SHADOW_SIZE, 0,
					 GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
		float border[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
		glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);

		glBindFramebuffer(GL_FRAMEBUFFER, fbo);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTex, 0);
		glDrawBuffer(GL_NONE);
		glReadBuffer(GL_NONE);
		if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
			std::cerr << "[渲染器] Shadow FBO 初始化失败!" << std::endl;
		}
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
	};
	initDepthTarget(shadowFBO, shadowDepthTex);
	initDepthTarget(staticShadowFBO, staticShadowDepthTex);
}

void SceneRenderer::createHdrFBO(int w, int h)
{
	if (hdrColorTex) glDeleteTextures(1, &hdrColorTex);
	if (hdrDepthTex) glDeleteTextures(1, &hdrDepthTex);
	if (hdrFBO)      glDeleteFramebuffers(1, &hdrFBO);

	// 2.5K/4K 高分屏下将内部 3D HDR 渲染分辨率限制在 1600px 宽以内（后处理双线性平滑上采样至原生屏，HUD/准星保持原生锐利）
	hdrWidth  = w;
	hdrHeight = h;
	if (hdrWidth > 1600) {
		float scale = 1600.0f / (float)hdrWidth;
		hdrWidth  = 1600;
		hdrHeight = (int)(hdrHeight * scale + 0.5f);
		if (hdrHeight < 1) hdrHeight = 1;
	}

	glGenFramebuffers(1, &hdrFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, hdrFBO);

	// 浮点 HDR 颜色纹理（GL_R11F_G11F_B10F 减半显存带宽，不兼容时回退至 GL_RGBA16F）
	glGenTextures(1, &hdrColorTex);
	glBindTexture(GL_TEXTURE_2D, hdrColorTex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_R11F_G11F_B10F, hdrWidth, hdrHeight, 0, GL_RGB, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glGenerateMipmap(GL_TEXTURE_2D);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, hdrColorTex, 0);

	// 深度纹理（供后处理 SSAO 读取线性深度）
	glGenTextures(1, &hdrDepthTex);
	glBindTexture(GL_TEXTURE_2D, hdrDepthTex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, hdrWidth, hdrHeight, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, hdrDepthTex, 0);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		glBindTexture(GL_TEXTURE_2D, hdrColorTex);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, hdrWidth, hdrHeight, 0, GL_RGBA, GL_FLOAT, NULL);
		glGenerateMipmap(GL_TEXTURE_2D);
		if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
			std::cerr << "[渲染器] HDR FBO 初始化失败!" << std::endl;
		}
	}
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void SceneRenderer::createEmberParticles()
{
	// 280 个悬浮在球场与四角火盆上空的魔法火星/光尘粒子
	emberCount = 280;
	std::vector<float> data;
	data.reserve(emberCount * 4);
	auto r01 = []() { return (float)rand() / (float)RAND_MAX; };

	for (int i = 0; i < emberCount; i++) {
		float x, y, z;
		if (i < 120) {
			// 环绕扩大后球场四角火盆缓缓上升的暖金火星
			const float bx[4] = { 63.0f, -63.0f, 63.0f, -63.0f };
			const float bz[4] = { 40.0f,  40.0f, -40.0f, -40.0f };
			int k = i % 4;
			x = bx[k] + (r01() - 0.5f) * 5.0f;
			z = bz[k] + (r01() - 0.5f) * 5.0f;
			y = 7.4f + r01() * 3.2f;
		}
		else {
			// 散布于整个魁地奇赛场空气中的微弱魔法浮尘
			float ang = r01() * 2.0f * (float)M_PI;
			float rad = sqrt(r01());
			x = cos(ang) * rad * 74.0f;
			z = sin(ang) * rad * 46.0f;
			y = 1.0f + r01() * 15.0f;
		}
		data.push_back(x);
		data.push_back(y);
		data.push_back(z);
		data.push_back(r01());
	}

	glGenVertexArrays(1, &emberVAO);
	glBindVertexArray(emberVAO);
	glGenBuffers(1, &emberVBO);
	glBindBuffer(GL_ARRAY_BUFFER, emberVBO);
	glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 4 * sizeof(float), BUFFER_OFFSET(0));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, 4 * sizeof(float), BUFFER_OFFSET(3 * sizeof(float)));
	glBindVertexArray(0);
}

void SceneRenderer::resize(int width, int height)
{
	if (width <= 0 || height <= 0) return;
	if (width == fbWidth && height == fbHeight) return;
	fbWidth = width;
	fbHeight = height;
	createHdrFBO(fbWidth, fbHeight);
}

// ---------------------------------------------------------------------
// Pass 0：2048x2048 实时阴影贴图（静态层按太阳角度缓存 + 动态层极速 Blit 增量叠加）
// ---------------------------------------------------------------------
void SceneRenderer::renderStaticShadow(const LightingState& light, const TriMesh& staticShadowMesh)
{
	glm::vec3 L = glm::normalize(light.sunDir);
	glm::vec3 lightPos = L * 175.0f;
	glm::mat4 lightView = glm::lookAt(lightPos, glm::vec3(0.0f, 3.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
	float ext = 112.0f;
	glm::mat4 lightProj = glm::ortho(-ext, ext, -92.0f, 92.0f, 10.0f, 380.0f);
	lightSpaceMatrix = lightProj * lightView;

	glViewport(0, 0, SHADOW_SIZE, SHADOW_SIZE);
	glBindFramebuffer(GL_FRAMEBUFFER, staticShadowFBO);
	glClear(GL_DEPTH_BUFFER_BIT);
	glEnable(GL_DEPTH_TEST);
	glDepthMask(GL_TRUE);
	glEnable(GL_POLYGON_OFFSET_FILL);
	glPolygonOffset(2.2f, 4.0f);

	glUseProgram(shadowProg);
	glUniformMatrix4fv(shLightSpaceLoc, 1, GL_FALSE, &lightSpaceMatrix[0][0]);
	glUniform1i(shUseSkinLoc, 0);
	static const glm::mat4 identity4(1.0f);
	glUniformMatrix4fv(shModelLoc, 1, GL_FALSE, &identity4[0][0]);
	if (staticShadowMesh.vertexCount() > 0) {
		staticShadowMesh.draw();
	}

	glDisable(GL_POLYGON_OFFSET_FILL);
	copyStaticShadowToActive();
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void SceneRenderer::copyStaticShadowToActive()
{
	glBindFramebuffer(GL_READ_FRAMEBUFFER, staticShadowFBO);
	glBindFramebuffer(GL_DRAW_FRAMEBUFFER, shadowFBO);
	glBlitFramebuffer(0, 0, SHADOW_SIZE, SHADOW_SIZE,
					  0, 0, SHADOW_SIZE, SHADOW_SIZE,
					  GL_DEPTH_BUFFER_BIT, GL_NEAREST);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void SceneRenderer::beginDynamicShadowPass()
{
	shadowPass = true;
	glBindFramebuffer(GL_READ_FRAMEBUFFER, staticShadowFBO);
	glBindFramebuffer(GL_DRAW_FRAMEBUFFER, shadowFBO);
	glBlitFramebuffer(0, 0, SHADOW_SIZE, SHADOW_SIZE,
					  0, 0, SHADOW_SIZE, SHADOW_SIZE,
					  GL_DEPTH_BUFFER_BIT, GL_NEAREST);

	glViewport(0, 0, SHADOW_SIZE, SHADOW_SIZE);
	glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
	glEnable(GL_DEPTH_TEST);
	glDepthMask(GL_TRUE);
	glEnable(GL_POLYGON_OFFSET_FILL);
	glPolygonOffset(2.2f, 4.0f);

	glUseProgram(shadowProg);
	glUniformMatrix4fv(shLightSpaceLoc, 1, GL_FALSE, &lightSpaceMatrix[0][0]);
	glUniform1i(shUseSkinLoc, 0);
}

void SceneRenderer::beginShadowPass(const LightingState& light)
{
	shadowPass = true;
	glm::vec3 L = glm::normalize(light.sunDir);
	glm::vec3 lightPos = L * 175.0f;
	glm::mat4 lightView = glm::lookAt(lightPos, glm::vec3(0.0f, 3.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
	float ext = 112.0f;
	glm::mat4 lightProj = glm::ortho(-ext, ext, -92.0f, 92.0f, 10.0f, 380.0f);
	lightSpaceMatrix = lightProj * lightView;

	glViewport(0, 0, SHADOW_SIZE, SHADOW_SIZE);
	glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
	glClear(GL_DEPTH_BUFFER_BIT);
	glEnable(GL_POLYGON_OFFSET_FILL);
	glPolygonOffset(2.2f, 4.0f);

	glUseProgram(shadowProg);
	glUniformMatrix4fv(shLightSpaceLoc, 1, GL_FALSE, &lightSpaceMatrix[0][0]);
	glUniform1i(shUseSkinLoc, 0);
}

void SceneRenderer::endShadowPass()
{
	glDisable(GL_POLYGON_OFFSET_FILL);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	shadowPass = false;
}

// ---------------------------------------------------------------------
// 静态合批烘焙 & 绘制
// ---------------------------------------------------------------------
static bool vec3Near(const glm::vec3& a, const glm::vec3& b)
{
	return fabsf(a.x - b.x) < 0.005f && fabsf(a.y - b.y) < 0.005f && fabsf(a.z - b.z) < 0.005f;
}

void SceneRenderer::beginStaticBake(std::vector<StaticBatch>& outBatches, TriMesh& outShadowMesh)
{
	bakingStatic     = true;
	bakeTarget       = &outBatches;
	bakeShadowTarget = &outShadowMesh;
}

void SceneRenderer::endStaticBake()
{
	if (bakeTarget) {
		for (size_t i = 0; i < bakeTarget->size(); i++) {
			(*bakeTarget)[i].mesh.upload();
		}
	}
	if (bakeShadowTarget) {
		bakeShadowTarget->upload();
	}
	bakingStatic     = false;
	bakeTarget       = NULL;
	bakeShadowTarget = NULL;
}

void SceneRenderer::drawStaticBatch(const StaticBatch& batch)
{
	if (shadowPass || batch.mesh.vertexCount() == 0) return;

	static const glm::mat4 identity4(1.0f);
	static const glm::mat3 identity3(1.0f);
	const Material& mat = batch.mat;

	glUniformMatrix4fv(pbrModelLoc, 1, GL_FALSE, &identity4[0][0]);
	glUniformMatrix3fv(pbrNormalMatLoc, 1, GL_FALSE, &identity3[0][0]);
	glUniform3fv(pbrMatColorLoc, 1, &mat.color[0]);
	glUniform1f(pbrMatRoughLoc, mat.roughness);
	glUniform1f(pbrMatMetalLoc, mat.metallic);
	glUniform3fv(pbrMatEmissiveLoc, 1, &mat.emissive[0]);
	glUniform1i(pbrMatSurfLoc, (int)mat.surfaceType);
	glUniform2fv(pbrUvScaleLoc, 1, &mat.uvScale[0]);
	glUniform1i(pbrRecvShadowLoc, mat.receiveShadow ? 1 : 0);
	int animMode = (mat.surfaceType == SURF_FLAME) ? 2 : (mat.isFlag ? 1 : mat.windMode);
	glUniform1i(pbrIsFlagLoc, animMode);

	if (mat.texture != 0) {
		glUniform1i(pbrUseTexLoc, 1);
		if (mat.texture != boundTex) {
			glBindTexture(GL_TEXTURE_2D, mat.texture);
			boundTex = mat.texture;
		}
	}
	else {
		glUniform1i(pbrUseTexLoc, 0);
	}
	batch.mesh.draw();
}

void SceneRenderer::drawShadowMesh(const TriMesh& mesh)
{
	if (!shadowPass || mesh.vertexCount() == 0) return;
	static const glm::mat4 identity4(1.0f);
	glUniformMatrix4fv(shModelLoc, 1, GL_FALSE, &identity4[0][0]);
	mesh.draw();
}

bool SceneRenderer::isSphereVisible(const glm::vec3& center, float radius) const
{
	for (int i = 0; i < 6; i++) {
		const glm::vec4& p = frustumPlanes[i];
		if (p.x * center.x + p.y * center.y + p.z * center.z + p.w < -radius) {
			return false;
		}
	}
	return true;
}

// ---------------------------------------------------------------------
// Pass 1：HDR 主场景（先配置 PBR 主着色器，场景几何绘制完再绘制利用 Early-Z 的天空穹顶）
// ---------------------------------------------------------------------
void SceneRenderer::beginMainPass(const glm::mat4& view, const glm::mat4& proj, const glm::vec3& eye,
								  const LightingState& light, float time)
{
	shadowPass = false;

	// 提取当前帧 6 个视锥裁剪平面（Gribb-Hartmann），用于跳过视野外 4 万面飞贼与动态树冠/火把绘制
	glm::mat4 vp = proj * view;
	glm::vec4 r0(vp[0][0], vp[1][0], vp[2][0], vp[3][0]);
	glm::vec4 r1(vp[0][1], vp[1][1], vp[2][1], vp[3][1]);
	glm::vec4 r2(vp[0][2], vp[1][2], vp[2][2], vp[3][2]);
	glm::vec4 r3(vp[0][3], vp[1][3], vp[2][3], vp[3][3]);
	frustumPlanes[0] = r3 + r0;
	frustumPlanes[1] = r3 - r0;
	frustumPlanes[2] = r3 + r1;
	frustumPlanes[3] = r3 - r1;
	frustumPlanes[4] = r3 + r2;
	frustumPlanes[5] = r3 - r2;
	for (int i = 0; i < 6; i++) {
		float len = sqrtf(frustumPlanes[i].x * frustumPlanes[i].x +
						  frustumPlanes[i].y * frustumPlanes[i].y +
						  frustumPlanes[i].z * frustumPlanes[i].z);
		if (len > 1e-6f) frustumPlanes[i] /= len;
	}

	glViewport(0, 0, hdrWidth, hdrHeight);
	glBindFramebuffer(GL_FRAMEBUFFER, hdrFBO);
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glEnable(GL_DEPTH_TEST);
	glDepthMask(GL_TRUE);
	glDepthFunc(GL_LESS);

	// 绑定 PBR 主着色器并传递相机、阴影贴图与大气光照参数
	glUseProgram(pbrProg);
	glUniformMatrix4fv(pbrViewLoc, 1, GL_FALSE, &view[0][0]);
	glUniformMatrix4fv(pbrProjLoc, 1, GL_FALSE, &proj[0][0]);
	glUniformMatrix4fv(pbrLightSpaceLoc, 1, GL_FALSE, &lightSpaceMatrix[0][0]);
	glUniform3fv(pbrEyeLoc, 1, &eye[0]);

	glUniform3fv(pbrSunDirLoc, 1, &light.sunDir[0]);
	glUniform3fv(pbrSunColLoc, 1, &light.sunColor[0]);
	glUniform3fv(pbrSkyAmbLoc, 1, &light.skyAmbient[0]);
	glUniform3fv(pbrGndAmbLoc, 1, &light.groundAmbient[0]);
	glUniform1i(pbrFireOnLoc, light.fireOn ? 1 : 0);
	glUniform3fv(pbrFirePosLoc, 4, &light.firePos[0][0]);
	glUniform3fv(pbrFireColLoc, 1, &light.fireColor[0]);
	glUniform3fv(pbrSpellPosLoc, 1, &light.spellLightPos[0]);
	glUniform3fv(pbrSpellColLoc, 1, &light.spellLightColor[0]);
	glUniform3fv(pbrFogColLoc, 1, &light.fogColor[0]);
	glUniform3fv(pbrFogSunLoc, 1, &light.fogSunColor[0]);
	glUniform1f(pbrFogDensLoc, light.fogDensity);
	glUniform1i(pbrSkyModeLoc, light.skyMode);
	glUniform1f(pbrTimeLoc, time);

	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, shadowDepthTex);
	glUniform1i(pbrShadowMapLoc, 1);
	glUniform1i(pbrTexLoc, 0);
	glUniform1i(pbrUseSkinLoc, 0);
	glActiveTexture(GL_TEXTURE0);
	boundTex = 0xFFFFFFFFu;
}

void SceneRenderer::drawSky(const glm::mat4& view, const glm::mat4& proj, const glm::vec3& eye,
							const LightingState& light, float time)
{
	// 利用硬件 Early-Z 仅对深度为 1.0 的未遮挡背景像素执行天空着色，跳过约 65% 被地形/场馆遮挡像素
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LEQUAL);
	glDepthMask(GL_FALSE);
	glUseProgram(skyProg);
	glm::mat4 invVP = glm::inverse(proj * view);
	glUniformMatrix4fv(skyInvVPLoc, 1, GL_FALSE, &invVP[0][0]);
	glUniform3fv(skyEyeLoc, 1, &eye[0]);
	glUniform3fv(skySunDirLoc, 1, &light.sunDir[0]);
	glUniform1f(skyTimeLoc, time);
	glUniform1i(skyModeLoc, light.skyMode);
	glBindVertexArray(emptyVAO);
	glDrawArrays(GL_TRIANGLES, 0, 3);
	glBindVertexArray(0);
	glDepthMask(GL_TRUE);
	glDepthFunc(GL_LESS);
}

void SceneRenderer::draw(const TriMesh& mesh, const glm::mat4& model, const Material& mat, bool castShadow)
{
	if (bakingStatic && bakeTarget) {
		if (castShadow && bakeShadowTarget) {
			bakeShadowTarget->appendTransformed(mesh, model, glm::vec2(1.0f));
		}
		int matchIdx = -1;
		for (size_t i = 0; i < bakeTarget->size(); i++) {
			const StaticBatch& b = (*bakeTarget)[i];
			if (b.mat.texture == mat.texture &&
				b.mat.surfaceType == mat.surfaceType &&
				b.mat.receiveShadow == mat.receiveShadow &&
				b.mat.isFlag == mat.isFlag &&
				b.mat.windMode == mat.windMode &&
				b.castShadow == castShadow &&
				fabsf(b.mat.roughness - mat.roughness) < 0.005f &&
				fabsf(b.mat.metallic - mat.metallic) < 0.005f &&
				vec3Near(b.mat.color, mat.color) &&
				vec3Near(b.mat.emissive, mat.emissive)) {
				matchIdx = (int)i;
				break;
			}
		}
		if (matchIdx < 0) {
			StaticBatch nb;
			nb.mat = mat;
			nb.mat.uvScale = glm::vec2(1.0f);
			nb.castShadow = castShadow;
			bakeTarget->push_back(nb);
			matchIdx = (int)bakeTarget->size() - 1;
		}
		(*bakeTarget)[matchIdx].mesh.appendTransformed(mesh, model, mat.uvScale);
		return;
	}

	if (shadowPass) {
		if (!castShadow) return;
		glUniformMatrix4fv(shModelLoc, 1, GL_FALSE, &model[0][0]);
		mesh.draw();
		return;
	}

	glm::mat3 nMat = glm::transpose(glm::inverse(glm::mat3(model)));
	glUniformMatrix4fv(pbrModelLoc, 1, GL_FALSE, &model[0][0]);
	glUniformMatrix3fv(pbrNormalMatLoc, 1, GL_FALSE, &nMat[0][0]);
	glUniform3fv(pbrMatColorLoc, 1, &mat.color[0]);
	glUniform1f(pbrMatRoughLoc, mat.roughness);
	glUniform1f(pbrMatMetalLoc, mat.metallic);
	glUniform3fv(pbrMatEmissiveLoc, 1, &mat.emissive[0]);
	glUniform1i(pbrMatSurfLoc, (int)mat.surfaceType);
	glUniform2fv(pbrUvScaleLoc, 1, &mat.uvScale[0]);
	glUniform1i(pbrRecvShadowLoc, mat.receiveShadow ? 1 : 0);
	int animMode = (mat.surfaceType == SURF_FLAME) ? 2 : (mat.isFlag ? 1 : mat.windMode);
	glUniform1i(pbrIsFlagLoc, animMode);

	if (mat.texture != 0) {
		glUniform1i(pbrUseTexLoc, 1);
		if (mat.texture != boundTex) {
			glBindTexture(GL_TEXTURE_2D, mat.texture);
			boundTex = mat.texture;
		}
	}
	else {
		glUniform1i(pbrUseTexLoc, 0);
	}
	mesh.draw();
}

void SceneRenderer::drawSkinned(const TriMesh& mesh, const glm::mat4& model, const Material& mat,
								const glm::mat4* boneMats, int boneCount, bool castShadow)
{
	int count = (boneCount > 16) ? 16 : boneCount;
	if (shadowPass) {
		if (!castShadow) return;
		glEnable(GL_CULL_FACE);
		glCullFace(GL_BACK);
		glUniform1i(shUseSkinLoc, 1);
		glUniformMatrix4fv(shBonesLoc, count, GL_FALSE, &boneMats[0][0][0]);
		glUniformMatrix4fv(shModelLoc, 1, GL_FALSE, &model[0][0]);
		mesh.draw();
		glUniform1i(shUseSkinLoc, 0);
		glDisable(GL_CULL_FACE);
		return;
	}

	// 仅对闭合高模蒙皮网格开启背面剔除（减少约 50% 光栅化开销，不影响双面植被与旗帜）
	glEnable(GL_CULL_FACE);
	glCullFace(GL_BACK);
	glUniform1i(pbrUseSkinLoc, 1);
	glUniformMatrix4fv(pbrBonesLoc, count, GL_FALSE, &boneMats[0][0][0]);
	draw(mesh, model, mat, castShadow);
	glUniform1i(pbrUseSkinLoc, 0);
	glDisable(GL_CULL_FACE);
}

// ---------------------------------------------------------------------
// 魔法火星与漂浮光尘粒子（在 HDR FBO 中叠加，自动产生柔光泛光）
// ---------------------------------------------------------------------
void SceneRenderer::drawEmbers(const glm::mat4& view, const glm::mat4& proj, float time, bool isNight)
{
	glUseProgram(emberProg);
	glUniformMatrix4fv(embViewLoc, 1, GL_FALSE, &view[0][0]);
	glUniformMatrix4fv(embProjLoc, 1, GL_FALSE, &proj[0][0]);
	glUniform1f(embTimeLoc, time);
	glUniform1i(embNightLoc, isNight ? 1 : 0);

	glEnable(GL_PROGRAM_POINT_SIZE);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE);
	glDepthMask(GL_FALSE);
	glBindVertexArray(emberVAO);
	glDrawArrays(GL_POINTS, 0, emberCount);
	glBindVertexArray(0);
	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
	glDisable(GL_PROGRAM_POINT_SIZE);
}

// ---------------------------------------------------------------------
// Pass 2：HDR 多级 Mipmap 生成 + SSAO + Bloom + ACES 色调映射输出至屏幕
// ---------------------------------------------------------------------
void SceneRenderer::endMainAndPostProcess(float zNear, float zFar, float exposure)
{
	// 为 HDR 场景颜色纹理生成 Mipmap（供 post_fshader 采样 mip 2/4/5 实现高效多尺度泛光）
	glBindTexture(GL_TEXTURE_2D, hdrColorTex);
	glGenerateMipmap(GL_TEXTURE_2D);

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, fbWidth, fbHeight);
	glDisable(GL_DEPTH_TEST);

	glUseProgram(postProg);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, hdrColorTex);
	glUniform1i(postColorLoc, 0);

	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, hdrDepthTex);
	glUniform1i(postDepthLoc, 1);

	glUniform1f(postNearLoc, zNear);
	glUniform1f(postFarLoc,  zFar);
	glUniform1f(postExpLoc,  exposure);

	glBindVertexArray(emptyVAO);
	glDrawArrays(GL_TRIANGLES, 0, 3);
	glBindVertexArray(0);
	glEnable(GL_DEPTH_TEST);
}

void SceneRenderer::clean()
{
	if (pbrProg)    glDeleteProgram(pbrProg);
	if (shadowProg) glDeleteProgram(shadowProg);
	if (skyProg)    glDeleteProgram(skyProg);
	if (postProg)   glDeleteProgram(postProg);
	if (emberProg)  glDeleteProgram(emberProg);
	if (emptyVAO)   glDeleteVertexArrays(1, &emptyVAO);
	if (emberVBO)   glDeleteBuffers(1, &emberVBO);
	if (emberVAO)   glDeleteVertexArrays(1, &emberVAO);
	if (shadowDepthTex) glDeleteTextures(1, &shadowDepthTex);
	if (shadowFBO)  glDeleteFramebuffers(1, &shadowFBO);
	if (staticShadowDepthTex) glDeleteTextures(1, &staticShadowDepthTex);
	if (staticShadowFBO) glDeleteFramebuffers(1, &staticShadowFBO);
	if (hdrColorTex) glDeleteTextures(1, &hdrColorTex);
	if (hdrDepthTex) glDeleteTextures(1, &hdrDepthTex);
	if (hdrFBO)     glDeleteFramebuffers(1, &hdrFBO);
}
