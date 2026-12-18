#include "SpellVfx.h"
#include <cmath>
#include <cstdlib>

static float rand01()
{
	return (float)rand() / (float)RAND_MAX;
}

static glm::vec3 randUnitDir()
{
	float z = rand01() * 2.0f - 1.0f;
	float a = rand01() * 2.0f * (float)M_PI;
	float r = sqrtf(glm::max(0.0f, 1.0f - z * z));
	return glm::vec3(r * cosf(a), z, r * sinf(a));
}

SpellVfx::SpellVfx()
	: program(0), vao(0), vbo(0),
	  viewLoc(-1), projLoc(-1), timeLoc(-1),
	  castTimer(0.0f), castMaxTime(0.38f), castTarget(0.0f), castHit(false),
	  impactTimer(0.0f), impactPos(0.0f), impactGold(false),
	  trailAccum(0.0f), pullSparkAccum(0.0f), elapsed(0.0f)
{
	particles.reserve(260);
	verts.reserve(4096);
}

void SpellVfx::init()
{
	program = InitShader("shaders/spell_vshader.glsl", "shaders/spell_fshader.glsl");
	viewLoc = glGetUniformLocation(program, "view");
	projLoc = glGetUniformLocation(program, "projection");
	timeLoc = glGetUniformLocation(program, "time");

	glGenVertexArrays(1, &vao);
	glBindVertexArray(vao);
	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, 4096 * sizeof(SpellVertex), NULL, GL_DYNAMIC_DRAW);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(SpellVertex), BUFFER_OFFSET(0));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(SpellVertex), BUFFER_OFFSET(sizeof(glm::vec3)));
	glEnableVertexAttribArray(2);
	glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(SpellVertex), BUFFER_OFFSET(sizeof(glm::vec3) + sizeof(glm::vec2)));
	glEnableVertexAttribArray(3);
	glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(SpellVertex), BUFFER_OFFSET(sizeof(glm::vec3) + sizeof(glm::vec2) + sizeof(glm::vec4)));
	glBindVertexArray(0);
}

void SpellVfx::spawnCastBurst(const glm::vec3& wandTip, const glm::vec3& aimDir,
							  const glm::vec3& targetPos, bool didHit)
{
	castTimer  = castMaxTime;
	castTarget = targetPos;
	castHit    = didHit;

	// 杖尖爆发 46 颗高速冷白/银蓝拖尾魔法火花（带锥形喷射与空气湍流）
	glm::vec3 fwd = glm::normalize(aimDir);
	glm::vec3 ref = (fabsf(fwd.y) < 0.9f) ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
	glm::vec3 right = glm::normalize(glm::cross(ref, fwd));
	glm::vec3 up = glm::cross(fwd, right);

	for (int i = 0; i < 46; i++) {
		if (particles.size() >= 240) particles.erase(particles.begin());
		float ang = rand01() * 2.0f * (float)M_PI;
		float spread = (i < 16) ? (0.12f + rand01() * 0.35f) : (0.35f + rand01() * 0.95f);
		float spd = (i < 16) ? (14.0f + rand01() * 18.0f) : (3.5f + rand01() * 8.5f);
		glm::vec3 dir = glm::normalize(fwd + (right * cosf(ang) + up * sinf(ang)) * spread);

		SpellParticle p;
		p.pos        = wandTip + dir * (0.02f + rand01() * 0.08f);
		p.vel        = dir * spd;
		p.color      = (i % 3 == 0) ? glm::vec3(3.4f, 4.2f, 5.5f) : glm::vec3(1.1f, 3.0f, 6.2f);
		p.maxLife    = 0.24f + rand01() * 0.38f;
		p.life       = p.maxLife;
		p.size       = 0.024f + rand01() * 0.042f;
		p.stretch    = 2.8f + rand01() * 3.5f;
		p.suckToWand = false;
		p.seed       = rand01() * 30.0f;
		particles.push_back(p);
	}
}

void SpellVfx::spawnImpactBurst(const glm::vec3& pos, bool goldTint)
{
	impactTimer = 0.50f;
	impactPos   = pos;
	impactGold  = goldTint;

	// 命中或捕获瞬间爆发 58 颗璀璨星尘火花（命中飞贼时其中一半会在爆散后被飞来咒吸回魔杖！）
	for (int i = 0; i < 58; i++) {
		if (particles.size() >= 240) particles.erase(particles.begin());
		glm::vec3 d = randUnitDir();
		float spd = goldTint ? (2.5f + rand01() * 6.5f) : (5.0f + rand01() * 13.0f);

		SpellParticle p;
		p.pos = pos + d * (0.08f + rand01() * 0.25f);
		p.vel = d * spd;
		if (goldTint) {
			p.color = (i % 2 == 0) ? glm::vec3(4.6f, 3.5f, 1.1f) : glm::vec3(3.2f, 3.8f, 4.6f);
		}
		else {
			p.color = (i % 3 == 0) ? glm::vec3(4.2f, 4.5f, 5.2f)
								   : ((i % 3 == 1) ? glm::vec3(1.4f, 3.6f, 6.8f) : glm::vec3(4.4f, 3.2f, 1.0f));
		}
		p.maxLife    = goldTint ? (0.45f + rand01() * 0.65f) : (0.55f + rand01() * 0.55f);
		p.life       = p.maxLife;
		p.size       = 0.032f + rand01() * 0.055f;
		p.stretch    = goldTint ? 2.2f : 3.2f;
		p.suckToWand = (!goldTint && (i % 2 == 0));
		p.seed       = rand01() * 40.0f;
		particles.push_back(p);
	}
}

void SpellVfx::update(float dt, const glm::vec3& wandTip, bool castingTrail,
					  bool pullingSnitch, const glm::vec3& snitchPos)
{
	elapsed += dt;
	if (castTimer   > 0.0f) castTimer   = glm::max(0.0f, castTimer   - dt);
	if (impactTimer > 0.0f) impactTimer = glm::max(0.0f, impactTimer - dt);

	// 1. 挥杖轨迹轻盈银蓝魔力微尘
	if (castingTrail) {
		trailAccum += dt * 75.0f;
		while (trailAccum >= 1.0f) {
			trailAccum -= 1.0f;
			if (particles.size() >= 240) particles.erase(particles.begin());
			SpellParticle p;
			p.pos        = wandTip + randUnitDir() * 0.018f;
			p.vel        = randUnitDir() * (0.45f + rand01() * 0.9f);
			p.color      = glm::vec3(1.4f, 3.2f, 6.0f);
			p.maxLife    = 0.22f + rand01() * 0.20f;
			p.life       = p.maxLife;
			p.size       = 0.022f + rand01() * 0.024f;
			p.stretch    = 1.4f;
			p.suckToWand = false;
			p.seed       = rand01() * 20.0f;
			particles.push_back(p);
		}
	}

	// 2. 白色牵引线拉动飞贼期间，持续从飞贼剥离细碎白银星尘沿线飞向魔杖（《霍格沃茨之遗》标志双向魔力流！）
	if (pullingSnitch) {
		pullSparkAccum += dt * 68.0f;
		while (pullSparkAccum >= 1.0f) {
			pullSparkAccum -= 1.0f;
			if (particles.size() >= 240) particles.erase(particles.begin());
			glm::vec3 toW = wandTip - snitchPos;
			float d = glm::length(toW);
			glm::vec3 dir = (d > 0.1f) ? (toW / d) : glm::vec3(0, 1, 0);
			SpellParticle p;
			p.pos        = snitchPos + randUnitDir() * (0.14f + rand01() * 0.24f);
			p.vel        = dir * (10.0f + rand01() * 14.0f) + randUnitDir() * 2.8f;
			p.color      = (rand01() < 0.72f) ? glm::vec3(3.8f, 4.1f, 4.8f) : glm::vec3(4.2f, 3.3f, 1.3f);
			p.maxLife    = 0.28f + rand01() * 0.30f;
			p.life       = p.maxLife;
			p.size       = 0.026f + rand01() * 0.032f;
			p.stretch    = 3.4f;
			p.suckToWand = true;
			p.seed       = rand01() * 50.0f;
			particles.push_back(p);
		}
	}

	// 3. 更新粒子动力学（空气阻力 + 涡流旋涡 + 飞来咒回吸牵引）
	for (size_t i = 0; i < particles.size(); ) {
		SpellParticle& p = particles[i];
		p.life -= dt;
		if (p.life <= 0.0f) {
			particles[i] = particles.back();
			particles.pop_back();
			continue;
		}
		float age = p.maxLife - p.life;
		// 柔和三维旋涡扰动（Curl-like swirl）
		glm::vec3 swirl(sinf(elapsed * 9.0f + p.seed),
						cosf(elapsed * 8.2f + p.seed * 1.3f),
						sinf(elapsed * 10.5f + p.seed * 0.7f));
		p.vel += swirl * (4.5f * dt);

		if (p.suckToWand && pullingSnitch && age > 0.10f) {
			glm::vec3 toW = wandTip - p.pos;
			float dist = glm::length(toW);
			if (dist > 0.15f) {
				p.vel += (toW / dist) * (46.0f * dt);
			}
			else {
				p.life = 0.0f;
			}
		}

		p.vel *= expf(-2.6f * dt);
		p.pos += p.vel * dt;
		i++;
	}
}

void SpellVfx::getDynamicLight(const glm::vec3& wandTip, glm::vec3& outPos, glm::vec3& outColor) const
{
	outPos = wandTip;
	outColor = glm::vec3(0.0f);
	if (castTimer > 0.0f) {
		float f = castTimer / castMaxTime;
		float intensity = f * f * 18.0f;
		outColor += glm::vec3(0.45f, 0.78f, 1.35f) * intensity;
	}
	if (impactTimer > 0.0f && impactGold) {
		float f = impactTimer / 0.50f;
		outPos = impactPos;
		outColor += glm::vec3(1.35f, 1.05f, 0.42f) * (f * f * 10.0f);
	}
}

void SpellVfx::pushQuad(const glm::vec3& p00, const glm::vec3& p10, const glm::vec3& p11, const glm::vec3& p01,
						const glm::vec4& color, float mode, float param)
{
	glm::vec2 prm(mode, param);
	verts.push_back({ p00, glm::vec2(0, 0), color, prm });
	verts.push_back({ p10, glm::vec2(1, 0), color, prm });
	verts.push_back({ p11, glm::vec2(1, 1), color, prm });
	verts.push_back({ p00, glm::vec2(0, 0), color, prm });
	verts.push_back({ p11, glm::vec2(1, 1), color, prm });
	verts.push_back({ p01, glm::vec2(0, 1), color, prm });
}

void SpellVfx::pushBillboard(const glm::vec3& center, const glm::vec3& right, const glm::vec3& up,
							 float halfW, float halfH, const glm::vec4& color, float mode, float param)
{
	glm::vec3 rx = right * halfW;
	glm::vec3 uy = up * halfH;
	pushQuad(center - rx - uy, center + rx - uy, center + rx + uy, center - rx + uy, color, mode, param);
}

void SpellVfx::pushCurvedRibbon(const std::vector<glm::vec3>& pts, const glm::vec3& eye,
								float halfWidth, const glm::vec4& color, float scrollSpeed)
{
	int n = (int)pts.size();
	if (n < 2) return;
	glm::vec2 prm(2.0f, scrollSpeed);

	glm::vec3 prevL(0.0f), prevR(0.0f);
	for (int i = 0; i < n; i++) {
		float u = (float)i / (float)(n - 1);
		glm::vec3 tangent;
		if (i == 0)          tangent = pts[1] - pts[0];
		else if (i == n - 1) tangent = pts[n - 1] - pts[n - 2];
		else                 tangent = pts[i + 1] - pts[i - 1];
		if (glm::length(tangent) < 1e-5f) tangent = glm::vec3(0, 0, 1);
		tangent = glm::normalize(tangent);

		glm::vec3 toEye = eye - pts[i];
		if (glm::length(toEye) < 1e-4f) toEye = glm::vec3(0, 1, 0);
		glm::vec3 side = glm::cross(tangent, glm::normalize(toEye));
		if (glm::length(side) < 1e-4f) side = glm::vec3(1, 0, 0);
		side = glm::normalize(side);

		// 两端自然尖锐收束
		float taper = 0.35f + 0.65f * sinf(u * (float)M_PI);
		glm::vec3 curL = pts[i] - side * (halfWidth * taper);
		glm::vec3 curR = pts[i] + side * (halfWidth * taper);

		if (i > 0) {
			float uPrev = (float)(i - 1) / (float)(n - 1);
			verts.push_back({ prevL, glm::vec2(uPrev, 0.0f), color, prm });
			verts.push_back({ curL,  glm::vec2(u,     0.0f), color, prm });
			verts.push_back({ curR,  glm::vec2(u,     1.0f), color, prm });
			verts.push_back({ prevL, glm::vec2(uPrev, 0.0f), color, prm });
			verts.push_back({ curR,  glm::vec2(u,     1.0f), color, prm });
			verts.push_back({ prevR, glm::vec2(uPrev, 1.0f), color, prm });
		}
		prevL = curL;
		prevR = curR;
	}
}

void SpellVfx::draw(const glm::mat4& view, const glm::mat4& proj, const glm::vec3& eye, float time,
					const glm::vec3& wandTip, bool snitchLocked,
					bool pullingSnitch, const glm::vec3& snitchPos)
{
	verts.clear();

	// 从观察矩阵直接提取相机右方向与上方向（用于精确面向相机的光晕与火花公告板）
	glm::vec3 camRight(view[0][0], view[1][0], view[2][0]);
	glm::vec3 camUp   (view[0][1], view[1][1], view[2][1]);

	// ---------- A. 准星锁中飞贼时，杖尖亮起柔和星芒蓄力光晕 ----------
	if (snitchLocked && castTimer <= 0.0f && !pullingSnitch) {
		float pulse = 0.72f + 0.28f * sinf(time * 11.0f);
		pushBillboard(wandTip, camRight, camUp, 0.14f * pulse, 0.10f * pulse,
					  glm::vec4(0.95f, 2.4f, 4.2f, 0.85f * pulse), 0.0f, 0.0f);
	}

	// ---------- B. 方案 A：施法瞬间杖尖蓝白变形镜头爆闪 + 扩散冲击波 + 扭曲多股闪电光带 ----------
	if (castTimer > 0.0f) {
		float f = castTimer / castMaxTime;		// 1.0 -> 0.0
		float age = 1.0f - f;					// 0.0 -> 1.0
		float flashFade = powf(f, 1.65f);

		glm::vec3 targetP = castHit ? snitchPos : castTarget;
		glm::vec3 diff = targetP - wandTip;
		float len = glm::length(diff);
		glm::vec3 dir = (len > 0.1f) ? (diff / len) : glm::vec3(0, 0, 1);
		glm::vec3 ref = (fabsf(dir.y) < 0.9f) ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
		glm::vec3 rAxis = glm::normalize(glm::cross(ref, dir));
		glm::vec3 uAxis = glm::cross(dir, rAxis);

		// 1. 杖尖变形宽银幕蓝白爆闪（水平拉宽呈现电影级 Anamorphic Lens Flare！）
		float flareW = 0.22f + 0.42f * flashFade;
		float flareH = 0.14f + 0.22f * flashFade;
		pushBillboard(wandTip, camRight, camUp, flareW, flareH,
					  glm::vec4(1.35f, 3.2f, 6.2f, flashFade * 1.15f), 0.0f, 0.0f);

		// 2. 杖尖垂直于施法方向向外扩散的扰动冲击波纹
		float rippleR = 0.06f + age * 0.46f;
		glm::vec3 rippleC = wandTip + dir * (0.04f + age * 0.28f);
		pushBillboard(rippleC, rAxis, uAxis, rippleR, rippleR,
					  glm::vec4(1.1f, 2.8f, 5.8f, flashFade * 0.95f), 1.0f, 0.0f);

		// 3. 高速前冲的扭曲蓝白电光主束 + 双螺旋流光触须（彻底告别笔直生硬圆柱！）
		if (len > 0.3f && f > 0.12f) {
			float boltFade = glm::clamp((f - 0.12f) / 0.88f, 0.0f, 1.0f);
			// 光束前端在 0.11 秒内疾速贯穿至目标
			float headProg = glm::clamp(age / 0.28f, 0.08f, 1.0f);
			const int segs = 28;
			std::vector<glm::vec3> corePts(segs), tendrilA(segs), tendrilB(segs);

			for (int i = 0; i < segs; i++) {
				float u = (float)i / (float)(segs - 1);
				float along = u * headProg;
				glm::vec3 baseP = wandTip + dir * (len * along);
				float env = sinf(u * (float)M_PI);

				// 有机折跃电光扰动（随时间高速闪烁抖动）
				float jag1 = sinf(u * 19.0f - time * 42.0f) * 0.16f + cosf(u * 37.0f + time * 55.0f) * 0.07f;
				float jag2 = cosf(u * 23.0f - time * 38.0f) * 0.14f + sinf(u * 41.0f - time * 48.0f) * 0.06f;
				float scaleAmp = glm::min(1.0f, len / 18.0f) * env;
				corePts[i] = baseP + (rAxis * jag1 + uAxis * jag2) * scaleAmp;

				// 两条相互缠绕的银蓝螺旋魔力触须
				float swirlA = u * 16.0f - time * 26.0f;
				float radT = (0.08f + 0.26f * env) * glm::min(1.0f, len / 14.0f);
				tendrilA[i] = baseP + (rAxis * cosf(swirlA) + uAxis * sinf(swirlA)) * radT;
				tendrilB[i] = baseP + (rAxis * cosf(swirlA + (float)M_PI) + uAxis * sinf(swirlA + (float)M_PI)) * (radT * 0.85f);
			}

			pushCurvedRibbon(corePts,  eye, 0.085f * boltFade + 0.015f, glm::vec4(1.4f, 3.4f, 6.8f, boltFade * 1.10f), 16.0f);
			pushCurvedRibbon(tendrilA, eye, 0.052f * boltFade + 0.010f, glm::vec4(0.8f, 2.4f, 5.5f, boltFade * 0.78f), 20.0f);
			pushCurvedRibbon(tendrilB, eye, 0.045f * boltFade + 0.008f, glm::vec4(1.8f, 2.9f, 5.8f, boltFade * 0.68f), 18.0f);

			// 光束最前端的炽亮魔咒彗星光核
			glm::vec3 headP = corePts.back();
			pushBillboard(headP, camRight, camUp, 0.42f * boltFade, 0.28f * boltFade,
						  glm::vec4(1.8f, 3.8f, 6.8f, boltFade * 1.15f), 0.0f, 0.0f);
		}
	}

	// ---------- C. 命中/捕获瞬间的璀璨冲击波纹 + 星芒光晕 ----------
	if (impactTimer > 0.0f) {
		float f = impactTimer / 0.50f;
		float age = 1.0f - f;
		float fade = f * f;
		glm::vec3 impCol = impactGold ? glm::vec3(4.5f, 3.3f, 1.0f) : glm::vec3(1.5f, 3.4f, 6.2f);
		float r = 0.35f + age * (impactGold ? 1.8f : 2.6f);
		pushBillboard(impactPos, camRight, camUp, r, r, glm::vec4(impCol, fade * 1.05f), 1.0f, 3.5f);
		pushBillboard(impactPos, camRight, camUp, r * 0.95f, r * 0.55f, glm::vec4(impCol * 1.15f, fade * 1.10f), 0.0f, 0.0f);
	}

	// ---------- D. 白色魔法牵引线（弯曲张力纤维 + UV 由飞贼高速回吸流向魔杖 + 双白银缠绕丝） ----------
	if (pullingSnitch) {
		glm::vec3 diff = snitchPos - wandTip;
		float len = glm::length(diff);
		if (len > 0.12f) {
			glm::vec3 dir = diff / len;
			glm::vec3 ref = (fabsf(dir.y) < 0.9f) ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
			glm::vec3 rAxis = glm::normalize(glm::cross(ref, dir));
			glm::vec3 uAxis = glm::cross(dir, rAxis);

			const int segs = 32;
			std::vector<glm::vec3> mainLine(segs), wisp1(segs), wisp2(segs);
			float bowAmp = glm::clamp(len * 0.032f, 0.04f, 0.65f);

			for (int i = 0; i < segs; i++) {
				float u = (float)i / (float)(segs - 1);
				glm::vec3 baseP = glm::mix(wandTip, snitchPos, u);
				float env = sinf(u * (float)M_PI);

				// 带拉扯弹性张力的微弧曲线 + 细微高频绷紧震颤
				float vib = sinf(u * 14.0f + time * 30.0f) * 0.035f * env;
				mainLine[i] = baseP + uAxis * (-bowAmp * env + vib) + rAxis * (cosf(u * 11.0f + time * 24.0f) * 0.035f * env);

				// 两条精致白银螺旋魔法丝缠绕主牵引线，向魔杖方向高速旋转收缩
				float ph = u * 18.0f + time * 22.0f;
				float rad = (0.04f + 0.15f * env) * glm::clamp(len / 8.0f, 0.35f, 1.0f);
				wisp1[i] = mainLine[i] + (rAxis * cosf(ph) + uAxis * sinf(ph)) * rad;
				wisp2[i] = mainLine[i] + (rAxis * cosf(ph + (float)M_PI) + uAxis * sinf(ph + (float)M_PI)) * (rad * 0.78f);
			}

			// 负 scrollSpeed (-16.0) 让明亮白色魔力纹理视觉上由飞贼高速流回魔杖！
			pushCurvedRibbon(mainLine, eye, 0.058f, glm::vec4(3.4f, 3.7f, 4.3f, 1.05f), -16.0f);
			pushCurvedRibbon(wisp1,    eye, 0.034f, glm::vec4(2.4f, 2.8f, 3.8f, 0.78f), -22.0f);
			pushCurvedRibbon(wisp2,    eye, 0.028f, glm::vec4(2.8f, 3.1f, 3.8f, 0.68f), -19.0f);

			// 杖尖与飞贼两端的柔光白色锚点星芒
			float p = 0.85f + 0.15f * sinf(time * 18.0f);
			pushBillboard(wandTip,   camRight, camUp, 0.22f * p, 0.14f * p, glm::vec4(2.6f, 3.2f, 4.5f, 0.95f), 0.0f, 0.0f);
			pushBillboard(snitchPos, camRight, camUp, 0.55f * p, 0.55f * p, glm::vec4(3.4f, 3.6f, 4.2f, 0.95f), 1.0f, 1.2f);
		}
	}

	// ---------- E. 动态 3D 体积火花与星尘粒子（沿速度向量拉长形成动态模糊拖尾！） ----------
	for (size_t i = 0; i < particles.size(); i++) {
		const SpellParticle& pt = particles[i];
		float lifeRatio = glm::clamp(pt.life / pt.maxLife, 0.0f, 1.0f);
		float alpha = powf(lifeRatio, 0.75f);
		float spd = glm::length(pt.vel);

		glm::vec3 axisA = camRight;
		glm::vec3 axisB = camUp;
		float hw = pt.size * (0.55f + 0.45f * lifeRatio);
		float hh = hw;

		if (spd > 1.5f && pt.stretch > 1.1f) {
			// 将速度向量投影到相机屏幕平面，沿飞行方向拉长形成锐利电影拖尾火花！
			glm::vec3 toEye = glm::normalize(eye - pt.pos);
			glm::vec3 vProj = pt.vel - toEye * glm::dot(pt.vel, toEye);
			float vpLen = glm::length(vProj);
			if (vpLen > 0.25f) {
				axisA = vProj / vpLen;
				axisB = glm::normalize(glm::cross(toEye, axisA));
				hw = hw * glm::clamp(1.0f + vpLen * 0.14f * pt.stretch, 1.2f, 5.8f);
			}
		}
		pushBillboard(pt.pos, axisA, axisB, hw, hh, glm::vec4(pt.color, alpha), 3.0f, pt.seed);
	}

	if (verts.empty()) return;

	glUseProgram(program);
	glUniformMatrix4fv(viewLoc, 1, GL_FALSE, &view[0][0]);
	glUniformMatrix4fv(projLoc, 1, GL_FALSE, &proj[0][0]);
	glUniform1f(timeLoc, time);

	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(SpellVertex), verts.data(), GL_DYNAMIC_DRAW);

	glEnable(GL_DEPTH_TEST);
	glDepthMask(GL_FALSE);
	glEnable(GL_BLEND);
	glBlendFunc(GL_ONE, GL_ONE);		// 物理加法发光混合 -> 自动触发 HDR 泛光 Bloom！
	glDrawArrays(GL_TRIANGLES, 0, (GLsizei)verts.size());
	glDisable(GL_BLEND);
	glDepthMask(GL_TRUE);
	glBindVertexArray(0);
}

void SpellVfx::clean()
{
	if (vbo)     glDeleteBuffers(1, &vbo);
	if (vao)     glDeleteVertexArrays(1, &vao);
	if (program) glDeleteProgram(program);
	vbo = vao = program = 0;
}
