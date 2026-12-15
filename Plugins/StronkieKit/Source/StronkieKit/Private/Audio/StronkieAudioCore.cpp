// Stronkie Soft Unreal Kit - audio core. See StronkieAudioCore.h
// Created By Mark Stronks, Stronkie Soft (c) 2026
#include "Audio/StronkieAudioCore.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#ifndef STRONKIE_AUDIO_TEST          // in Unreal (the test build outside Unreal defines this)
#include "CoreMinimal.h"
THIRD_PARTY_INCLUDES_START
#endif
#define POCKETMOD_IMPLEMENTATION
#include "../ThirdParty/pocketmod.h"
#ifndef STRONKIE_AUDIO_TEST
THIRD_PARTY_INCLUDES_END
#endif

namespace StronkieAudio
{
	static uint32_t Rd32(const uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }
	static uint16_t Rd16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }

	bool ParseWav(const uint8_t* B, size_t Size, FSample& Out)
	{
		if (!B || Size < 44 || memcmp(B, "RIFF", 4) != 0 || memcmp(B + 8, "WAVE", 4) != 0)
			return false;
		int Format = 0, Channels = 0, Rate = 0, Bits = 0;
		const uint8_t* Data = nullptr; size_t DataSize = 0;
		size_t Pos = 12;
		while (Pos + 8 <= Size)
		{
			const uint32_t Len = Rd32(B + Pos + 4);
			const uint8_t* Chunk = B + Pos + 8;
			const size_t Avail = Size - (Pos + 8);
			if (memcmp(B + Pos, "fmt ", 4) == 0 && Len >= 16 && Avail >= 16)
			{
				Format = Rd16(Chunk); Channels = Rd16(Chunk + 2); Rate = (int)Rd32(Chunk + 4); Bits = Rd16(Chunk + 14);
				if (Format == 0xFFFE && Len >= 26) Format = Rd16(Chunk + 24); // WAVE_FORMAT_EXTENSIBLE
			}
			else if (memcmp(B + Pos, "data", 4) == 0)
			{
				Data = Chunk; DataSize = std::min<size_t>(Len, Avail);
			}
			Pos += 8 + Len + (Len & 1);
		}
		if (!Data || Channels < 1 || Channels > 2 || Rate < 1000 || !(Format == 1 || Format == 3))
			return false;
		const int Bps = Bits / 8;
		if (Bps < 1 || Bps > 4 || (Format == 3 && Bits != 32)) return false;
		const size_t N = DataSize / Bps;
		Out.Channels = Channels; Out.Rate = Rate;
		Out.Data.resize(N - N % Channels);
		for (size_t i = 0; i < Out.Data.size(); ++i)
		{
			const uint8_t* s = Data + i * Bps;
			float v = 0.f;
			if (Format == 3) { float f; memcpy(&f, s, 4); v = f; }
			else if (Bits == 8) v = (s[0] - 128) / 128.f;
			else if (Bits == 16) v = (int16_t)Rd16(s) / 32768.f;
			else if (Bits == 24) v = (float)((int32_t)((s[0] << 8) | (s[1] << 16) | ((uint32_t)s[2] << 24)) >> 8) / 8388608.f;
			else v = (int32_t)Rd32(s) / 2147483648.f;
			Out.Data[i] = v;
		}
		return !Out.Data.empty();
	}

	FMixer::FMixer() {}
	FMixer::~FMixer() { FreeSlot(Mods[0]); FreeSlot(Mods[1]); }

	void FMixer::FreeSlot(FModSlot& S)
	{
		delete S.Ctx; S.Ctx = nullptr;
		S.Bytes.clear(); S.bActive = false;
	}

	void FMixer::StartSlot(FModSlot& S, const uint8_t* Bytes, size_t Size, bool bLoop)
	{
		FreeSlot(S);
		S.Bytes.assign(Bytes, Bytes + Size);
		S.Ctx = new pocketmod_context();
		if (!pocketmod_init(S.Ctx, S.Bytes.data(), (int)S.Bytes.size(), Rate))
		{
			FreeSlot(S);
			return;
		}
		S.bLoop = bLoop;
		S.bActive = true;
	}

	bool FMixer::PlayModule(const uint8_t* Bytes, size_t Size, bool bLoop, float Fade)
	{
		std::lock_guard<std::mutex> G(Lock);
		// the current song fades out in slot 1
		FreeSlot(Mods[1]);
		if (Mods[0].bActive)
		{
			std::swap(Mods[0], Mods[1]);
			Mods[1].Target = 0.f;
			Mods[1].Step = Fade > 0.f ? 1.f / (Fade * Rate) : 1.f;
		}
		StartSlot(Mods[0], Bytes, Size, bLoop);
		if (!Mods[0].bActive) return false;
		Mods[0].Gain = Fade > 0.f ? 0.f : 1.f;
		Mods[0].Target = 1.f;
		Mods[0].Step = Fade > 0.f ? 1.f / (Fade * Rate) : 1.f;
		return true;
	}

	void FMixer::StopModule(float Fade)
	{
		std::lock_guard<std::mutex> G(Lock);
		for (FModSlot& S : Mods)
			if (S.bActive) { S.Target = 0.f; S.Step = Fade > 0.f ? 1.f / (Fade * Rate) : 1.f; }
	}

	bool FMixer::IsModulePlaying()
	{
		std::lock_guard<std::mutex> G(Lock);
		return Mods[0].bActive && Mods[0].Target > 0.f;
	}

	int FMixer::PlaySample(std::shared_ptr<const FSample> Sample, float Volume, float Pan, float Pitch, bool bLoop, bool bMusicBus)
	{
		if (!Sample || Sample->Frames() == 0) return -1;
		std::lock_guard<std::mutex> G(Lock);
		int Best = 0; double BestPos = -1.0;
		for (int i = 0; i < MaxVoices; ++i)
		{
			if (!Voices[i].Sample) { Best = i; BestPos = -2.0; break; }
			if (!Voices[i].bLoop && Voices[i].Pos > BestPos) { Best = i; BestPos = Voices[i].Pos; } // steal the oldest
		}
		FVoice& V = Voices[Best];
		V.Sample = Sample;
		V.Pos = 0.0;
		V.Inc = (double)Sample->Rate / Rate * std::max(0.05f, Pitch);
		Pan = std::min(1.f, std::max(-1.f, Pan));
		V.GainL = Volume * std::sqrt(0.5f * (1.f - Pan));
		V.GainR = Volume * std::sqrt(0.5f * (1.f + Pan));
		if (Sample->Channels == 2) { V.GainL *= 0.7071f; V.GainR *= 0.7071f; }
		V.GainL *= 1.4142f; V.GainR *= 1.4142f; // centre = full volume
		V.bLoop = bLoop; V.bMusic = bMusicBus;
		V.Id = NextId++;
		if (NextId > 1000000000) NextId = 1;
		return V.Id;
	}

	void FMixer::SetVoiceVolume(int Id, float Volume, float Pan)
	{
		std::lock_guard<std::mutex> G(Lock);
		for (FVoice& V : Voices)
		{
			if (!V.Sample || V.Id != Id) continue;
			Pan = std::min(1.f, std::max(-1.f, Pan));
			V.GainL = Volume * std::sqrt(0.5f * (1.f - Pan)) * 1.4142f;
			V.GainR = Volume * std::sqrt(0.5f * (1.f + Pan)) * 1.4142f;
			if (V.Sample->Channels == 2) { V.GainL *= 0.7071f; V.GainR *= 0.7071f; }
		}
	}

	void FMixer::StopVoice(int Id)
	{
		std::lock_guard<std::mutex> G(Lock);
		for (FVoice& V : Voices) if (V.Sample && V.Id == Id) V.Sample.reset();
	}

	void FMixer::StopAllVoices()
	{
		std::lock_guard<std::mutex> G(Lock);
		for (FVoice& V : Voices) V.Sample.reset();
	}

	bool FMixer::IsVoicePlaying(int Id)
	{
		std::lock_guard<std::mutex> G(Lock);
		for (FVoice& V : Voices) if (V.Sample && V.Id == Id) return true;
		return false;
	}

	void FMixer::RenderModule(FModSlot& S, float* Mix, int Frames)
	{
		ModBuf.resize((size_t)Frames * 2);
		int Done = 0;
		while (Done < Frames)
		{
			// pocketmod stops at every new pattern, so keep asking until the buffer is full
			const int Got = pocketmod_render(S.Ctx, ModBuf.data() + Done * 2, (Frames - Done) * (int)sizeof(float) * 2) / (int)(sizeof(float) * 2);
			if (Got <= 0) break;
			Done += Got;
			if (!S.bLoop && pocketmod_loop_count(S.Ctx) > 0) { S.Target = 0.f; S.Step = 1.f; break; }
		}
		for (int i = 0; i < Done; ++i)
		{
			if (S.Gain != S.Target)
			{
				S.Gain = S.Gain < S.Target ? std::min(S.Target, S.Gain + S.Step) : std::max(S.Target, S.Gain - S.Step);
			}
			const float L = ModBuf[i * 2], R = ModBuf[i * 2 + 1];
			// Amiga hard stereo, softened a little for headphones (75 / 25)
			const float g = S.Gain * 0.5f;
			Mix[i * 2] += (L * 0.75f + R * 0.25f) * g;
			Mix[i * 2 + 1] += (R * 0.75f + L * 0.25f) * g;
		}
		if (S.Gain <= 0.f && S.Target <= 0.f) FreeSlot(S);
	}

	void FMixer::RenderFloat(float* Out, int Frames)
	{
		memset(Out, 0, sizeof(float) * 2 * (size_t)Frames);
		std::lock_guard<std::mutex> G(Lock);
		if (bPaused) return;
		Scratch.assign((size_t)Frames * 2, 0.f);
		for (FModSlot& S : Mods) if (S.bActive) RenderModule(S, Scratch.data(), Frames);
		const float mv = MusicVol * MasterVol, sv = SfxVol * MasterVol;
		for (int i = 0; i < Frames * 2; ++i) Out[i] = Scratch[i] * mv;

		for (FVoice& V : Voices)
		{
			if (!V.Sample) continue;
			const FSample& S = *V.Sample;
			const int N = S.Frames();
			const float bus = V.bMusic ? mv : sv;
			for (int i = 0; i < Frames; ++i)
			{
				if (V.Pos >= N - 1)
				{
					if (V.bLoop && N > 1) V.Pos = std::fmod(V.Pos, (double)(N - 1));
					else { V.Sample.reset(); break; }
				}
				const int p = (int)V.Pos; const float f = (float)(V.Pos - p);
				float l, r;
				if (S.Channels == 2)
				{
					l = S.Data[p * 2] + (S.Data[p * 2 + 2] - S.Data[p * 2]) * f;
					r = S.Data[p * 2 + 1] + (S.Data[p * 2 + 3] - S.Data[p * 2 + 1]) * f;
				}
				else l = r = S.Data[p] + (S.Data[p + 1] - S.Data[p]) * f;
				Out[i * 2] += l * V.GainL * bus;
				Out[i * 2 + 1] += r * V.GainR * bus;
				V.Pos += V.Inc;
			}
		}
		// soft limiter: no harsh clipping when many sounds play at once
		for (int i = 0; i < Frames * 2; ++i)
		{
			const float x = Out[i];
			const float a = std::fabs(x);
			if (a > 0.8f) Out[i] = (x > 0 ? 1.f : -1.f) * (0.8f + 0.2f * std::tanh((a - 0.8f) / 0.2f));
		}
	}

	void FMixer::RenderS16(int16_t* Out, int Frames)
	{
		std::vector<float> Tmp((size_t)Frames * 2);
		RenderFloat(Tmp.data(), Frames);
		for (int i = 0; i < Frames * 2; ++i)
		{
			const float v = std::max(-1.f, std::min(1.f, Tmp[i]));
			Out[i] = (int16_t)std::lrint(v * 32767.f);
		}
	}
}
