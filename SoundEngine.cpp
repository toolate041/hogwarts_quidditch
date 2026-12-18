#include "SoundEngine.h"
#include <cmath>
#include <cstring>
#include <cstdio>
#include <vector>
#include <iostream>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static const int SAMPLE_RATE = 44100;
static const int BUF_FRAMES  = 1024;
static const int NUM_BUFS    = 4;

static inline float clampf(float x, float lo, float hi)
{
	return (x < lo) ? lo : ((x > hi) ? hi : x);
}

static inline float fastRandBipolar(unsigned int& s)
{
	s = s * 1664525u + 1013904223u;
	return ((float)((s >> 8) & 0x00FFFFFF) / 8388608.0f) - 1.0f;
}

// Paul Kellet 高精度粉红噪声滤波器：将白噪声转为自然温润的 -3dB/oct 气流噪声（彻底摆脱白噪刺耳沙沙声）
static inline float stepPinkNoise(float white, float b[7])
{
	b[0] = 0.99886f * b[0] + white * 0.0555179f;
	b[1] = 0.99332f * b[1] + white * 0.0750759f;
	b[2] = 0.96900f * b[2] + white * 0.1538520f;
	b[3] = 0.86650f * b[3] + white * 0.3104856f;
	b[4] = 0.55000f * b[4] + white * 0.5329522f;
	b[5] = -0.7616f * b[5] - white * 0.0168980f;
	float pink = b[0] + b[1] + b[2] + b[3] + b[4] + b[5] + b[6] + white * 0.5362f;
	b[6] = white * 0.115926f;
	return pink * 0.16f;
}

SoundEngine::SoundEngine()
	:
#ifdef _WIN32
	  hWaveOut(NULL), hEvent(NULL), hThread(NULL), csPtr(NULL),
#endif
	  initialized(false), running(false),
	  targetWindGain(0.0f), targetWindSpeed(0.0f), targetWindFP(0.0f),
	  curWindGain(0.0f), curWindSpeed(0.0f), curWindFP(0.0f),
	  gustPhaseL(0.0f), gustPhaseR(2.1f),
	  rngStateL(0x13579BDFu), rngStateR(0x2468ACE1u),
	  lp1L(0.0f), bp1L(0.0f), lp1R(0.0f), bp1R(0.0f),
	  lp2L(0.0f), lp2R(0.0f),
	  mountActive(false), mountIsUp(true), mountCursor(0), mountVol(0.8f),
	  spellAttackFrames(0)
{
	for (int i = 0; i < 7; i++) { pkL[i] = 0.0f; pkR[i] = 0.0f; }
	for (int i = 0; i < 4; i++) {
		spellVoices[i].active = false;
		spellVoices[i].cursor = 0;
		spellVoices[i].volume = 1.0f;
	}
}

SoundEngine::~SoundEngine()
{
	clean();
}

void SoundEngine::buildMountClips()
{
	unsigned int rng = 0x7A41C3B9u;
	for (int mode = 0; mode < 2; mode++) {
		bool up = (mode == 0);
		float dur = up ? 0.42f : 0.34f;
		int N = (int)(SAMPLE_RATE * dur);
		std::vector<float>& dst = up ? mountUpClip : mountDownClip;
		dst.assign(N * 2, 0.0f);

		float lpL = 0.0f, bpL = 0.0f, lpR = 0.0f, bpR = 0.0f;
		float pL[7] = { 0 }, pR[7] = { 0 };
		for (int i = 0; i < N; i++) {
			float u = (float)i / (float)N;
			float env = sinf(u * (float)M_PI);
			// 上扫帚：气流由低向高轻盈升腾；下扫帚：柔和下降落地气流
			float freq = up ? (180.0f + 460.0f * u) : (520.0f - 340.0f * u);
			float f = clampf(2.0f * sinf((float)M_PI * freq / SAMPLE_RATE), 0.01f, 0.42f);
			float nL = stepPinkNoise(fastRandBipolar(rng), pL);
			float nR = stepPinkNoise(fastRandBipolar(rng), pR);
			lpL += f * bpL; bpL += f * (nL - lpL - 0.65f * bpL);
			lpR += f * bpR; bpR += f * (nR - lpR - 0.65f * bpR);
			dst[i * 2 + 0] = clampf((bpL * 0.72f + lpL * 0.45f) * env * 1.15f, -1.0f, 1.0f);
			dst[i * 2 + 1] = clampf((bpR * 0.72f + lpR * 0.45f) * env * 1.15f, -1.0f, 1.0f);
		}
	}
}

bool SoundEngine::loadSpellWav(const char* path)
{
	spellAttackClip.clear();
	spellAttackFrames = 0;
	FILE* fp = fopen(path, "rb");
	if (!fp) return false;

	unsigned char hdr[12];
	if (fread(hdr, 1, 12, fp) != 12 || memcmp(hdr, "RIFF", 4) != 0 || memcmp(hdr + 8, "WAVE", 4) != 0) {
		fclose(fp);
		return false;
	}

	unsigned short channels = 2, bitsPerSample = 16;
	unsigned int sampleRate = SAMPLE_RATE;
	while (!feof(fp)) {
		unsigned char ch[8];
		if (fread(ch, 1, 8, fp) != 8) break;
		unsigned int sz = (unsigned int)ch[4] | ((unsigned int)ch[5] << 8) |
						  ((unsigned int)ch[6] << 16) | ((unsigned int)ch[7] << 24);
		if (memcmp(ch, "fmt ", 4) == 0 && sz >= 16) {
			unsigned char fmt[16];
			if (fread(fmt, 1, 16, fp) != 16) break;
			channels      = (unsigned short)(fmt[2] | (fmt[3] << 8));
			sampleRate    = (unsigned int)fmt[4] | ((unsigned int)fmt[5] << 8) |
							((unsigned int)fmt[6] << 16) | ((unsigned int)fmt[7] << 24);
			bitsPerSample = (unsigned short)(fmt[14] | (fmt[15] << 8));
			if (sz > 16) fseek(fp, (long)(sz - 16), SEEK_CUR);
		}
		else if (memcmp(ch, "data", 4) == 0 && bitsPerSample == 16 && (channels == 1 || channels == 2)) {
			int totalSamples = (int)(sz / 2);
			std::vector<short> raw(totalSamples);
			size_t got = fread(raw.data(), sizeof(short), totalSamples, fp);
			int inFrames = (int)got / channels;
			// 严格截取前 2 秒以内
			int maxInFrames = (int)(sampleRate * 2);
			if (inFrames > maxInFrames) inFrames = maxInFrames;
			if (inFrames > 0) {
				int outFrames = (sampleRate == SAMPLE_RATE) ? inFrames
								: (int)((double)inFrames * (double)SAMPLE_RATE / (double)sampleRate);
				spellAttackFrames = outFrames;
				spellAttackClip.resize(outFrames * 2);
				for (int i = 0; i < outFrames; i++) {
					int i0 = (sampleRate == SAMPLE_RATE) ? i
							 : (int)((double)i * (double)sampleRate / (double)SAMPLE_RATE);
					if (i0 >= inFrames) i0 = inFrames - 1;
					if (channels == 2) {
						spellAttackClip[i * 2 + 0] = (float)raw[i0 * 2 + 0] / 32768.0f;
						spellAttackClip[i * 2 + 1] = (float)raw[i0 * 2 + 1] / 32768.0f;
					}
					else {
						float v = (float)raw[i0] / 32768.0f;
						spellAttackClip[i * 2 + 0] = v;
						spellAttackClip[i * 2 + 1] = v;
					}
				}
			}
			break;
		}
		else {
			fseek(fp, (long)(sz + (sz & 1u)), SEEK_CUR);
		}
	}
	fclose(fp);
	return spellAttackFrames > 0;
}

void SoundEngine::init()
{
	if (initialized) return;
	buildMountClips();
	if (loadSpellWav("assets/audio/spell_attack.wav")) {
		std::cout << "[音效] 已加载咒语发射攻击音效 assets/audio/spell_attack.wav ("
				  << (float)spellAttackFrames / SAMPLE_RATE << "s)" << std::endl;
	}

#ifdef _WIN32
	CRITICAL_SECTION* cs = new CRITICAL_SECTION();
	InitializeCriticalSection(cs);
	csPtr = cs;

	HANDLE ev = CreateEventW(NULL, FALSE, FALSE, NULL);
	hEvent = ev;

	WAVEFORMATEX wf;
	ZeroMemory(&wf, sizeof(wf));
	wf.wFormatTag      = WAVE_FORMAT_PCM;
	wf.nChannels       = 2;
	wf.nSamplesPerSec  = SAMPLE_RATE;
	wf.wBitsPerSample  = 16;
	wf.nBlockAlign     = wf.nChannels * (wf.wBitsPerSample / 8);
	wf.nAvgBytesPerSec = wf.nSamplesPerSec * wf.nBlockAlign;

	HWAVEOUT hwo = NULL;
	MMRESULT res = waveOutOpen(&hwo, WAVE_MAPPER, &wf, (DWORD_PTR)ev, 0, CALLBACK_EVENT);
	if (res != MMSYSERR_NOERROR || !hwo) {
		std::cout << "[音效] 未检测到可用音频输出设备，已静默运行。" << std::endl;
		CloseHandle(ev);
		hEvent = NULL;
		DeleteCriticalSection(cs);
		delete cs;
		csPtr = NULL;
		return;
	}

	hWaveOut = hwo;
	running = true;
	initialized = true;

	HANDLE th = CreateThread(NULL, 0, audioThreadProc, this, 0, NULL);
	hThread = th;
	std::cout << "[音效] 实时柔和飞行风声引擎已启动（加速按住 E 时风声随速度自然呼啸）" << std::endl;
#endif
}

void SoundEngine::setWindParams(float gain, float speedNorm, bool firstPerson)
{
	if (!initialized) return;
#ifdef _WIN32
	CRITICAL_SECTION* cs = (CRITICAL_SECTION*)csPtr;
	EnterCriticalSection(cs);
	targetWindGain  = clampf(gain, 0.0f, 1.0f);
	targetWindSpeed = clampf(speedNorm, 0.0f, 1.0f);
	targetWindFP    = firstPerson ? 1.0f : 0.0f;
	LeaveCriticalSection(cs);
#endif
}

void SoundEngine::playMountWhoosh(bool mounting)
{
	if (!initialized) return;
#ifdef _WIN32
	CRITICAL_SECTION* cs = (CRITICAL_SECTION*)csPtr;
	EnterCriticalSection(cs);
	mountActive = true;
	mountIsUp   = mounting;
	mountCursor = 0;
	mountVol    = mounting ? 0.90f : 0.72f;
	LeaveCriticalSection(cs);
#endif
}

void SoundEngine::playSpellAttack(float volume)
{
	if (!initialized || spellAttackFrames <= 0) return;
#ifdef _WIN32
	CRITICAL_SECTION* cs = (CRITICAL_SECTION*)csPtr;
	EnterCriticalSection(cs);
	int slot = -1;
	for (int i = 0; i < 4; i++) {
		if (!spellVoices[i].active) { slot = i; break; }
	}
	if (slot < 0) slot = 0;
	spellVoices[slot].active = true;
	spellVoices[slot].cursor = 0;
	spellVoices[slot].volume = clampf(volume, 0.0f, 1.4f);
	LeaveCriticalSection(cs);
#endif
}

void SoundEngine::fillBuffer(short* outPCM, int frames)
{
	float tgtGain = 0.0f, tgtSpd = 0.0f, tgtFP = 0.0f;
	bool  mAct = false, mUp = true;
	int   mCur = 0;
	float mVol = 0.8f;
	SpellVoice localSpells[4];

#ifdef _WIN32
	CRITICAL_SECTION* cs = (CRITICAL_SECTION*)csPtr;
	EnterCriticalSection(cs);
	tgtGain = targetWindGain;
	tgtSpd  = targetWindSpeed;
	tgtFP   = targetWindFP;
	mAct    = mountActive;
	mUp     = mountIsUp;
	mCur    = mountCursor;
	mVol    = mountVol;
	for (int s = 0; s < 4; s++) localSpells[s] = spellVoices[s];
	LeaveCriticalSection(cs);
#endif

	const float dt = 1.0f / (float)SAMPLE_RATE;

	for (int i = 0; i < frames; i++) {
		// 平滑插值参数，彻底消除加速/减速咔嗒声
		curWindGain  += (tgtGain - curWindGain)  * 0.00075f;
		curWindSpeed += (tgtSpd  - curWindSpeed) * 0.00055f;
		curWindFP    += (tgtFP   - curWindFP)    * 0.00065f;

		float mixL = 0.0f, mixR = 0.0f;

		if (curWindGain > 0.0008f) {
			// 双耳轻微错相阵风呼吸调制（自然起伏感，绝非单调死板噪音）
			gustPhaseL += dt * (0.95f + 1.55f * curWindSpeed);
			gustPhaseR += dt * (1.12f + 1.72f * curWindSpeed);
			if (gustPhaseL > 6.283185f) gustPhaseL -= 6.283185f;
			if (gustPhaseR > 6.283185f) gustPhaseR -= 6.283185f;

			float gustL = 0.80f + 0.16f * sinf(gustPhaseL) + 0.06f * sinf(gustPhaseL * 2.3f);
			float gustR = 0.80f + 0.16f * cosf(gustPhaseR) + 0.06f * sinf(gustPhaseR * 2.1f);

			float pL = stepPinkNoise(fastRandBipolar(rngStateL), pkL);
			float pR = stepPinkNoise(fastRandBipolar(rngStateR), pkR);

			// 巴特沃斯临界阻尼二阶低通滤波（damping = 1.414，无共振尖峰、绝不刺耳！）
			// 截止频率随速度从 240Hz 平滑上扬至 680Hz，清晰听见风声渐强但彻底切掉刺耳高频！
			float cutHz = 240.0f + 420.0f * curWindSpeed + 75.0f * curWindFP;
			float f = clampf(2.0f * sinf((float)M_PI * cutHz / SAMPLE_RATE), 0.015f, 0.22f);
			const float damp = 1.414f; // Butterworth Q = 0.707 (平坦顺滑无尖啸)

			lp1L += f * bp1L;
			float hiL = pL - lp1L - damp * bp1L;
			bp1L += f * hiL;

			lp1R += f * bp1R;
			float hiR = pR - lp1R - damp * bp1R;
			bp1R += f * hiR;

			// 轻微柔和再滚降一次极高频，保留温润饱满的中低频疾风冲刷感
			float smoothA = clampf(f * 1.65f, 0.03f, 0.35f);
			lp2L += (lp1L - lp2L) * smoothA;
			lp2R += (lp1R - lp2R) * smoothA;

			// 精确增益补偿：让加速时清晰听见耳畔呼啸风声（约 -11dBFS，丰满舒适不刺耳）
			float airL = (lp2L * 1.45f + bp1L * 0.42f) * gustL;
			float airR = (lp2R * 1.45f + bp1R * 0.42f) * gustR;
			float gain = curWindGain * (0.95f + 0.25f * curWindFP);

			mixL = airL * gain;
			mixR = airR * gain;
		}

		// 叠加恢复的上下扫帚（F 键）柔和气流起降音效
		if (mAct) {
			const std::vector<float>& clip = mUp ? mountUpClip : mountDownClip;
			int totalFrames = (int)clip.size() / 2;
			if (mCur < totalFrames) {
				mixL += clip[mCur * 2 + 0] * mVol;
				mixR += clip[mCur * 2 + 1] * mVol;
				mCur++;
			}
			else {
				mAct = false;
			}
		}

		// 叠加咒语发射攻击音效
		for (int s = 0; s < 4; s++) {
			if (!localSpells[s].active) continue;
			int sc = localSpells[s].cursor;
			if (sc < spellAttackFrames) {
				mixL += spellAttackClip[sc * 2 + 0] * localSpells[s].volume;
				mixR += spellAttackClip[sc * 2 + 1] * localSpells[s].volume;
				localSpells[s].cursor++;
			}
			else {
				localSpells[s].active = false;
			}
		}

		// 柔和软限幅保护耳朵
		mixL = tanhf(mixL * 0.90f);
		mixR = tanhf(mixR * 0.90f);
		outPCM[i * 2 + 0] = (short)(mixL * 30000.0f);
		outPCM[i * 2 + 1] = (short)(mixR * 30000.0f);
	}

#ifdef _WIN32
	EnterCriticalSection(cs);
	if (mountActive && mountIsUp == mUp && mCur >= mountCursor) {
		mountCursor = mCur;
		mountActive = mAct;
	}
	for (int s = 0; s < 4; s++) {
		if (spellVoices[s].active && localSpells[s].cursor >= spellVoices[s].cursor) {
			spellVoices[s].cursor = localSpells[s].cursor;
			spellVoices[s].active = localSpells[s].active;
		}
	}
	LeaveCriticalSection(cs);
#endif
}

#ifdef _WIN32
unsigned long __stdcall SoundEngine::audioThreadProc(void* param)
{
	SoundEngine* self = (SoundEngine*)param;
	self->audioLoop();
	return 0;
}

void SoundEngine::audioLoop()
{
	HWAVEOUT hwo = (HWAVEOUT)hWaveOut;
	HANDLE   ev  = (HANDLE)hEvent;

	std::vector<short> pcm[NUM_BUFS];
	WAVEHDR hdr[NUM_BUFS];

	for (int b = 0; b < NUM_BUFS; b++) {
		pcm[b].assign(BUF_FRAMES * 2, 0);
		ZeroMemory(&hdr[b], sizeof(WAVEHDR));
		hdr[b].lpData         = (LPSTR)pcm[b].data();
		hdr[b].dwBufferLength = (DWORD)(BUF_FRAMES * 2 * sizeof(short));
		waveOutPrepareHeader(hwo, &hdr[b], sizeof(WAVEHDR));
		fillBuffer(pcm[b].data(), BUF_FRAMES);
		waveOutWrite(hwo, &hdr[b], sizeof(WAVEHDR));
	}

	while (running) {
		WaitForSingleObject(ev, 40);
		if (!running) break;
		for (int b = 0; b < NUM_BUFS; b++) {
			if (hdr[b].dwFlags & WHDR_DONE) {
				fillBuffer(pcm[b].data(), BUF_FRAMES);
				waveOutWrite(hwo, &hdr[b], sizeof(WAVEHDR));
			}
		}
	}

	waveOutReset(hwo);
	for (int b = 0; b < NUM_BUFS; b++) {
		waveOutUnprepareHeader(hwo, &hdr[b], sizeof(WAVEHDR));
	}
}
#endif

void SoundEngine::clean()
{
	if (!initialized) return;
	running = false;
#ifdef _WIN32
	if (hEvent) SetEvent((HANDLE)hEvent);
	if (hThread) {
		WaitForSingleObject((HANDLE)hThread, 1500);
		CloseHandle((HANDLE)hThread);
		hThread = NULL;
	}
	if (hWaveOut) {
		waveOutClose((HWAVEOUT)hWaveOut);
		hWaveOut = NULL;
	}
	if (hEvent) {
		CloseHandle((HANDLE)hEvent);
		hEvent = NULL;
	}
	if (csPtr) {
		CRITICAL_SECTION* cs = (CRITICAL_SECTION*)csPtr;
		DeleteCriticalSection(cs);
		delete cs;
		csPtr = NULL;
	}
#endif
	initialized = false;
}
