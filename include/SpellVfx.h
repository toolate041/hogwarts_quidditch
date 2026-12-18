#ifndef _SPELL_VFX_H_
#define _SPELL_VFX_H_

// =====================================================================
// SpellVfx：影视 /《霍格沃茨之遗》风格加法 HDR 体积魔咒特效系统
//   - 彻底告别生硬圆柱/圆球几何体，采用专属加法 HDR 着色器 + 实时粒子与弯曲能量光带：
//     1. 杖尖变形镜头光晕 + 六芒星爆闪 (Anamorphic Optical Flare)
//     2. 噪声扰动软边扩散冲击波纹 (Turbulent Shockwave Ripple)
//     3. 多股扭曲蓝白电光魔咒光带 + 双螺旋能量触须 (Organic Lightning Ribbons)
//     4. 白色拉扯感魔力纤维牵引丝（UV 由飞贼高速回吸流向魔杖）
//     5. 240 粒子动态物理池（杖尖爆射拖尾火花 + 挥杖光迹 + 命中爆散后回吸流光）
// =====================================================================

#include "Angel.h"
#include <vector>

struct SpellParticle {
	glm::vec3 pos;
	glm::vec3 vel;
	glm::vec3 color;
	float     life;
	float     maxLife;
	float     size;
	float     stretch;		// >1 时沿速度方向拉长形成动态模糊火花拖尾
	bool      suckToWand;	// true = 命中爆散后受飞来咒吸引，沿曲线飞回魔杖！
	float     seed;
};

struct SpellVertex {
	glm::vec3 pos;
	glm::vec2 uv;
	glm::vec4 color;
	glm::vec2 params;		// x = mode (0/1/2/3), y = scroll/seed
};

class SpellVfx
{
public:
	SpellVfx();

	void init();
	void update(float dt, const glm::vec3& wandTip, bool castingTrail,
				bool pullingSnitch, const glm::vec3& snitchPos);

	// 事件触发器：发射蓝白飞来咒 / 命中金色飞贼 / 捕获完成星尘庆祝
	void spawnCastBurst(const glm::vec3& wandTip, const glm::vec3& aimDir,
						const glm::vec3& targetPos, bool didHit);
	void spawnImpactBurst(const glm::vec3& pos, bool goldTint);

	// 渲染全部魔咒特效（必须在 HDR 主渲染遍中调用以自动触发多级 Mipmap Bloom！）
	void draw(const glm::mat4& view, const glm::mat4& proj, const glm::vec3& eye, float time,
			  const glm::vec3& wandTip, bool snitchLocked,
			  bool pullingSnitch, const glm::vec3& snitchPos);

	// 查询当前实时动态魔咒点光源（施法瞬间真实照亮魔杖、扫帚柄与周围物体！）
	void getDynamicLight(const glm::vec3& wandTip, glm::vec3& outPos, glm::vec3& outColor) const;

	void clean();

private:
	void pushQuad(const glm::vec3& p00, const glm::vec3& p10, const glm::vec3& p11, const glm::vec3& p01,
				  const glm::vec4& color, float mode, float param);
	void pushBillboard(const glm::vec3& center, const glm::vec3& right, const glm::vec3& up,
					   float halfW, float halfH, const glm::vec4& color, float mode, float param);
	void pushCurvedRibbon(const std::vector<glm::vec3>& pts, const glm::vec3& eye,
						  float halfWidth, const glm::vec4& color, float scrollSpeed);

	GLuint program, vao, vbo;
	GLint  viewLoc, projLoc, timeLoc;

	std::vector<SpellParticle> particles;
	std::vector<SpellVertex>   verts;

	// 当前正在播放的发射光束 / 杖尖爆闪 / 冲击波状态
	float     castTimer;		// 0.36 -> 0
	float     castMaxTime;
	glm::vec3 castTarget;
	bool      castHit;

	float     impactTimer;		// 0.48 -> 0
	glm::vec3 impactPos;
	bool      impactGold;

	float     trailAccum;
	float     pullSparkAccum;
	float     elapsed;
};

#endif
