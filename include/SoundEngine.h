#ifndef _SOUND_ENGINE_H_
#define _SOUND_ENGINE_H_

#include <vector>

// =====================================================================
// SoundEngine：零外部依赖 Windows winmm (waveOut) 44.1kHz 立体声实时飞行风声引擎
//   - 采用 Paul Kellet 粉红噪声 + 巴特沃斯二阶平滑低通滤波（无刺耳高频啸叫峰）
//   - 飞行与按 E 加速时，温润厚实的耳畔疾风呼啸声随速度实时平滑增强；减速/降落自然淡出
// =====================================================================

class SoundEngine
{
public:
	SoundEngine();
	~SoundEngine();

	void init();
	void clean();

	// 每帧更新飞行风声强度（gain ∈ [0, 1]，speedNorm ∈ [0, 1]，firstPerson 增强耳畔临场感）
	void setWindParams(float gain, float speedNorm, bool firstPerson);
	// 恢复上下扫帚（F 键骑乘起飞 / 降落）时的柔和气流呼啸音效
	void playMountWhoosh(bool mounting);
	// 播放用户提供的咒语发射攻击音效（assets/audio/spell_attack.wav 前两秒）
	void playSpellAttack(float volume = 0.95f);

private:
	void buildMountClips();
	bool loadSpellWav(const char* path);
	void fillBuffer(short* outPCM, int frames);

#ifdef _WIN32
	static unsigned long __stdcall audioThreadProc(void* param);
	void audioLoop();
	void* hWaveOut;
	void* hEvent;
	void* hThread;
	void* csPtr;
#endif

	bool          initialized;
	volatile bool running;

	// 目标风声参数（主线程写，音频线程平滑插值读取）
	float targetWindGain;
	float targetWindSpeed;
	float targetWindFP;

	// 音频线程内部平滑状态
	float curWindGain;
	float curWindSpeed;
	float curWindFP;
	float gustPhaseL;
	float gustPhaseR;
	unsigned int rngStateL;
	unsigned int rngStateR;

	// 左右声道 Paul Kellet 粉红噪声状态（天然 -3dB/oct 温润空气质感）
	float pkL[7];
	float pkR[7];

	// 左右声道二阶巴特沃斯无峰低通滤波器 (SVF, Q=0.707) + 暖风低频层
	float lp1L, bp1L, lp1R, bp1R;
	float lp2L, lp2R;

	// 上下扫帚（F 键）单发柔和气流音效
	std::vector<float> mountUpClip;
	std::vector<float> mountDownClip;
	bool  mountActive;
	bool  mountIsUp;
	int   mountCursor;
	float mountVol;

	// 咒语发射攻击音效（支持最多 4 发连续叠播）
	struct SpellVoice {
		bool  active;
		int   cursor;
		float volume;
	};
	std::vector<float> spellAttackClip;
	int        spellAttackFrames;
	SpellVoice spellVoices[4];
};

#endif
