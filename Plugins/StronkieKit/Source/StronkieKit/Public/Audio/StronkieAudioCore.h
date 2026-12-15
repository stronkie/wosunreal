// Stronkie Soft Unreal Kit - audio core (plain C++, no Unreal types, so it can be tested anywhere).
// One stereo stream that mixes: a real ProTracker MOD player (pocketmod, MIT) for the music,
// and up to 16 sound effect voices (WAV files). Unreal feeds this stream to the sound card.
// Created By Mark Stronks, Stronkie Soft (c) 2026
#pragma once

#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

struct pocketmod_context;

namespace StronkieAudio
{
	/** A sound effect, decoded to float, any rate, mono or stereo. */
	struct FSample
	{
		std::vector<float> Data;   // interleaved if Channels == 2
		int Channels = 1;
		int Rate = 44100;
		int Frames() const { return Channels > 0 ? (int)(Data.size() / Channels) : 0; }
	};

	/** Reads a PCM .wav (8/16/24/32-bit int or 32-bit float, mono/stereo). */
	bool ParseWav(const uint8_t* Bytes, size_t Size, FSample& Out);

	class FMixer
	{
	public:
		static constexpr int MaxVoices = 16;

		FMixer();
		~FMixer();

		void SetRate(int InRate) { Rate = InRate; }
		int GetRate() const { return Rate; }

		/** Starts a MOD (data is copied). FadeSeconds: fade the old song out and this one in. */
		bool PlayModule(const uint8_t* Bytes, size_t Size, bool bLoop, float FadeSeconds);
		void StopModule(float FadeSeconds);
		bool IsModulePlaying();

		/** Plays a sound effect; returns a voice id (or -1). Pan -1 = left, 0 = centre, 1 = right. */
		int PlaySample(std::shared_ptr<const FSample> Sample, float Volume, float Pan, float Pitch, bool bLoop, bool bMusicBus = false);
		void StopVoice(int Id);
		/** Changes a playing voice's volume and pan (ambience loops fade in and out with this). */
		void SetVoiceVolume(int Id, float Volume, float Pan = 0.f);
		void StopAllVoices();
		bool IsVoicePlaying(int Id);

		void SetMusicVolume(float V) { MusicVol = V; }
		void SetSfxVolume(float V) { SfxVol = V; }
		void SetMasterVolume(float V) { MasterVol = V; }
		void SetPaused(bool b) { bPaused = b; }

		/** Fills Frames stereo frames (interleaved). Called from the audio thread. */
		void RenderFloat(float* Out, int Frames);
		void RenderS16(int16_t* Out, int Frames);

	private:
		struct FModSlot
		{
			std::vector<uint8_t> Bytes;
			pocketmod_context* Ctx = nullptr;
			bool bLoop = true;
			float Gain = 0.f, Target = 1.f, Step = 0.f; // fades
			bool bActive = false;
		};
		struct FVoice
		{
			std::shared_ptr<const FSample> Sample;
			double Pos = 0.0, Inc = 1.0;
			float GainL = 1.f, GainR = 1.f;
			bool bLoop = false, bMusic = false;
			int Id = 0;
		};

		void StartSlot(FModSlot& Slot, const uint8_t* Bytes, size_t Size, bool bLoop);
		void FreeSlot(FModSlot& Slot);
		void RenderModule(FModSlot& Slot, float* Mix, int Frames);

		std::mutex Lock;
		int Rate = 48000;
		FModSlot Mods[2];      // [0] = now playing, [1] = fading out
		FVoice Voices[MaxVoices];
		int NextId = 1;
		std::vector<float> Scratch, ModBuf;
		float MusicVol = 0.8f, SfxVol = 1.f, MasterVol = 1.f;
		bool bPaused = false;
	};
}
