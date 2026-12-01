// Undermined - procedural audio.

#include "Audio/UMDSynth.h"
#include "Undermined.h"
#include "AudioDevice.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Sound/SoundWaveProcedural.h"
#include "TimerManager.h"

namespace
{
	using UMDSynth::FBuffer;
	using UMDSynth::SampleRate;

	struct FOnePole
	{
		float Y = 0.0f;
		float Process(float X, float CutoffHz)
		{
			const float A = 1.0f - FMath::Exp(-UE_TWO_PI * FMath::Max(CutoffHz, 1.0f) / SampleRate);
			Y += A * (X - Y);
			return Y;
		}
	};

	FBuffer Make(float Seconds) { FBuffer B; B.SetNumZeroed(FMath::Max(1, FMath::RoundToInt(Seconds * SampleRate))); return B; }
	float TimeOf(int32 i) { return static_cast<float>(i) / SampleRate; }

	void Normalize(FBuffer& B, float Peak)
	{
		float Max = 0.0001f;
		for (float V : B) { Max = FMath::Max(Max, FMath::Abs(V)); }
		const float G = Peak / Max;
		for (float& V : B) { V *= G; }
	}

	float Sat(float X) { X = FMath::Clamp(X, -3.0f, 3.0f); return X * (27.0f + X * X) / (27.0f + 9.0f * X * X); }

	void AddEcho(FBuffer& B, float Delay, float Gain, float Cutoff)
	{
		const int32 D = FMath::RoundToInt(Delay * SampleRate);
		FOnePole LP;
		const FBuffer Src = B;
		for (int32 i = D; i < B.Num(); ++i)
		{
			B[i] += LP.Process(Src[i - D], Cutoff) * Gain;
		}
	}

	void LoopFade(FBuffer& B, float Seconds)
	{
		const int32 F = FMath::Min(FMath::RoundToInt(Seconds * SampleRate), B.Num() / 3);
		for (int32 i = 0; i < F; ++i)
		{
			const float A = static_cast<float>(i) / F;
			B[i] = B[i] * A + B[B.Num() - F + i] * (1.0f - A);
		}
		B.SetNum(B.Num() - F);
	}

	/** Earthy rumble: low-passed noise body + falling sine thump. */
	void AddRumble(FBuffer& B, float Start, float Seconds, float Cutoff, float ThumpHz, float Decay, float Amp, int32 Seed)
	{
		FRandomStream R(Seed);
		FOnePole LP1, LP2;
		float Phase = 0.0f;
		const int32 S = FMath::RoundToInt(Start * SampleRate);
		const int32 N = FMath::RoundToInt(Seconds * SampleRate);
		for (int32 i = 0; i < N && S + i < B.Num(); ++i)
		{
			const float T = TimeOf(i);
			const float Body = LP2.Process(LP1.Process(R.FRandRange(-1, 1), Cutoff), Cutoff * 0.8f) * 3.0f;
			const float Env = FMath::Min(1.0f, T / 0.015f) * FMath::Exp(-T / Decay);
			const float F = FMath::Lerp(ThumpHz, ThumpHz * 0.55f, FMath::Min(1.0f, T / 0.5f));
			Phase += F / SampleRate;
			B[S + i] += (Body * Env + FMath::Sin(UE_TWO_PI * Phase) * FMath::Exp(-T / (Decay * 0.5f)) * 0.8f) * Amp;
		}
	}

	/** Patter of small falling pieces (dirt, stones). */
	void AddPatter(FBuffer& B, float From, float To, int32 Count, float Cutoff, float Amp, int32 Seed)
	{
		FRandomStream R(Seed);
		FOnePole LP;
		for (int32 k = 0; k < Count; ++k)
		{
			const int32 Start = FMath::RoundToInt(R.FRandRange(From, To) * SampleRate);
			const float A = R.FRandRange(0.3f, 1.0f) * Amp;
			for (int32 i = 0; i < 900 && Start + i < B.Num(); ++i)
			{
				B[Start + i] += LP.Process(R.FRandRange(-1, 1), Cutoff) * A * FMath::Exp(-i / 160.0f);
			}
		}
	}

	/** Inharmonic bell partials. */
	void AddBell(FBuffer& B, float Start, float Base, float Decay, float Amp)
	{
		const float Ratios[] = { 1.0f, 2.01f, 2.76f, 4.07f, 5.43f };
		const float Gains[] = { 1.0f, 0.55f, 0.35f, 0.18f, 0.1f };
		const int32 S = FMath::RoundToInt(Start * SampleRate);
		for (int32 i = 0; S + i < B.Num(); ++i)
		{
			const float T = TimeOf(i);
			float V = 0.0f;
			for (int32 k = 0; k < 5; ++k)
			{
				V += FMath::Sin(UE_TWO_PI * Base * Ratios[k] * T) * Gains[k] * FMath::Exp(-T / (Decay / (1.0f + k * 0.6f)));
			}
			B[S + i] += V * Amp * FMath::Min(1.0f, T / 0.004f);
		}
	}

	/** Brass-ish chord: stacked saws through a low-pass that opens with the swell. */
	void AddChord(FBuffer& B, float Start, float Len, const TArray<float>& Freqs, float Amp)
	{
		const int32 S = FMath::RoundToInt(Start * SampleRate);
		const int32 N = FMath::RoundToInt(Len * SampleRate);
		TArray<float> Phases;
		Phases.SetNumZeroed(Freqs.Num());
		FOnePole LP;
		for (int32 i = 0; i < N && S + i < B.Num(); ++i)
		{
			const float T = TimeOf(i);
			float V = 0.0f;
			for (int32 k = 0; k < Freqs.Num(); ++k)
			{
				Phases[k] += Freqs[k] * (1.0f + 0.004f * FMath::Sin(UE_TWO_PI * 5.0f * T + k)) / SampleRate;
				V += 2.0f * FMath::Frac(Phases[k]) - 1.0f;
			}
			const float Env = FMath::Min(1.0f, T / 0.12f) * FMath::Min(1.0f, (Len - T) / 0.4f);
			B[S + i] += LP.Process(V, 700.0f + 1600.0f * Env) * Env * Amp;
		}
	}
}

FBuffer UMDSynth::CountdownDrum(bool bGo)
{
	FBuffer B = Make(bGo ? 1.4f : 0.5f);
	AddRumble(B, 0.0f, bGo ? 1.2f : 0.45f, 500.0f, bGo ? 70.0f : 95.0f, bGo ? 0.25f : 0.09f, 1.0f, bGo ? 11 : 10);
	if (bGo)
	{
		AddChord(B, 0.05f, 1.2f, { 233.1f, 349.2f, 466.2f }, 0.35f);
	}
	Normalize(B, bGo ? 0.6f : 0.5f);
	return B;
}

FBuffer UMDSynth::Footstep(int32 Seed)
{
	FRandomStream R(Seed);
	FBuffer B = Make(0.16f);
	FOnePole LP;
	for (int32 i = 0; i < B.Num(); ++i)
	{
		const float T = TimeOf(i);
		B[i] = FMath::Sin(UE_TWO_PI * 85.0f * T) * FMath::Exp(-T / 0.025f) + LP.Process(R.FRandRange(-1, 1), 2600.0f) * FMath::Exp(-T / 0.03f) * 0.7f;
	}
	Normalize(B, 0.22f);
	return B;
}

FBuffer UMDSynth::BowlSet(int32 Seed)
{
	FRandomStream R(Seed);
	FBuffer B = Make(0.8f);
	// Clay knock: two damped modes.
	for (int32 i = 0; i < B.Num(); ++i)
	{
		const float T = TimeOf(i);
		B[i] = (FMath::Sin(UE_TWO_PI * 410.0f * T) * 0.8f + FMath::Sin(UE_TWO_PI * 1130.0f * T) * 0.35f) * FMath::Exp(-T / 0.035f);
	}
	// Slosh: band noise swelling and settling.
	FOnePole LP, HP;
	for (int32 i = 0; i < B.Num(); ++i)
	{
		const float T = TimeOf(i);
		const float N = R.FRandRange(-1, 1);
		const float Band = LP.Process(N, 1800.0f) - HP.Process(N, 500.0f);
		const float Env = FMath::Max(0.0f, FMath::Sin(UE_PI * FMath::Min(1.0f, T / 0.6f))) * (0.6f + 0.4f * FMath::Sin(UE_TWO_PI * 9.0f * T));
		B[i] += Band * Env * 0.9f;
	}
	Normalize(B, 0.45f);
	return B;
}

FBuffer UMDSynth::BowlLift(int32 Seed)
{
	FBuffer B = BowlSet(Seed + 5);
	for (int32 i = 0; i < B.Num(); ++i)
	{
		const float T = TimeOf(i);
		const float F = 880.0f + 440.0f * FMath::Min(1.0f, T / 0.3f);
		B[i] = B[i] * 0.6f + FMath::Sin(UE_TWO_PI * F * T) * FMath::Exp(-T / 0.2f) * 0.25f;
	}
	Normalize(B, 0.4f);
	return B;
}

FBuffer UMDSynth::RingPing(int32 Seed)
{
	FBuffer B = Make(1.6f);
	AddBell(B, 0.0f, 523.3f + (Seed % 3) * 8.0f, 0.9f, 0.6f);
	Normalize(B, 0.22f);
	return B;
}

FBuffer UMDSynth::WaterShimmer(float Seconds, int32 Seed)
{
	FRandomStream R(Seed);
	FBuffer B = Make(Seconds);
	FOnePole LP, HP;
	for (int32 i = 0; i < B.Num(); ++i)
	{
		const float T = TimeOf(i);
		const float N = R.FRandRange(-1, 1);
		const float Band = LP.Process(N, 3400.0f) - HP.Process(N, 1500.0f);
		const float Trem = 0.5f + 0.5f * FMath::Sin(UE_TWO_PI * 11.0f * T) * FMath::Sin(UE_TWO_PI * 2.0f * T / Seconds * 3.0f);
		B[i] = Band * Trem + FMath::Sin(UE_TWO_PI * 1760.0f * T) * 0.03f * Trem;
	}
	LoopFade(B, 0.4f);
	Normalize(B, 0.3f);
	return B;
}

FBuffer UMDSynth::DigStroke(int32 Seed)
{
	FRandomStream R(Seed);
	FBuffer B = Make(0.55f);
	// Spade bite: a metallic tick, then the earth thud and crumble.
	for (int32 i = 0; i < 2000 && i < B.Num(); ++i)
	{
		const float T = TimeOf(i);
		B[i] += FMath::Sin(UE_TWO_PI * 2300.0f * T) * FMath::Exp(-T / 0.006f) * 0.35f;
	}
	AddRumble(B, 0.01f, 0.35f, 700.0f, 90.0f, 0.06f, 0.8f, Seed);
	AddPatter(B, 0.08f, 0.45f, 18, 2200.0f, 0.25f, Seed + 1);
	Normalize(B, 0.5f);
	return B;
}

FBuffer UMDSynth::CaveIn(int32 Seed)
{
	FBuffer B = Make(3.2f);
	AddRumble(B, 0.0f, 3.0f, 260.0f, 48.0f, 0.9f, 1.2f, Seed);
	AddRumble(B, 0.35f, 2.0f, 420.0f, 62.0f, 0.4f, 0.6f, Seed + 2);
	AddPatter(B, 0.2f, 2.4f, 60, 1800.0f, 0.35f, Seed + 3);
	for (float& V : B) { V = Sat(V * 1.4f); }
	Normalize(B, 0.85f);
	return B;
}

FBuffer UMDSynth::MissThump(int32 Seed)
{
	FBuffer B = Make(0.7f);
	AddRumble(B, 0.0f, 0.6f, 380.0f, 70.0f, 0.12f, 1.0f, Seed);
	AddPatter(B, 0.05f, 0.4f, 8, 1600.0f, 0.2f, Seed + 1);
	Normalize(B, 0.45f);
	return B;
}

FBuffer UMDSynth::StoneWhistle(float Seconds)
{
	FBuffer B = Make(Seconds);
	FRandomStream R(5);
	FOnePole LP, HP;
	float Phase = 0.0f;
	for (int32 i = 0; i < B.Num(); ++i)
	{
		const float T = TimeOf(i) / Seconds;
		const float F = FMath::Lerp(820.0f, 360.0f, T * T);
		Phase += F / SampleRate;
		const float N = R.FRandRange(-1, 1);
		const float Air = LP.Process(N, 1800.0f + 1500.0f * T) - HP.Process(N, 500.0f);
		const float Env = FMath::Min(1.0f, T * 3.0f) * (0.2f + 0.8f * T);
		B[i] = (FMath::Sin(UE_TWO_PI * Phase) * 0.35f + Air) * Env;
	}
	Normalize(B, 0.4f);
	return B;
}

FBuffer UMDSynth::StoneImpact(int32 Seed)
{
	FBuffer B = Make(2.4f);
	AddRumble(B, 0.0f, 2.2f, 900.0f, 60.0f, 0.35f, 1.3f, Seed);
	AddPatter(B, 0.05f, 1.2f, 40, 3200.0f, 0.4f, Seed + 1);
	AddEcho(B, 0.18f, 0.3f, 500.0f);
	AddEcho(B, 0.41f, 0.18f, 300.0f);
	for (float& V : B) { V = Sat(V * 1.6f); }
	Normalize(B, 0.9f);
	return B;
}

FBuffer UMDSynth::Creak(int32 Seed)
{
	FRandomStream R(Seed);
	FBuffer B = Make(2.2f);
	float Phase = 0.0f;
	FOnePole LP;
	for (int32 i = 0; i < B.Num(); ++i)
	{
		const float T = TimeOf(i);
		const float F = 140.0f + 60.0f * FMath::Sin(UE_TWO_PI * 0.7f * T) + R.FRandRange(-6.0f, 6.0f);
		Phase += F / SampleRate;
		const float Stick = FMath::Pow(FMath::Frac(Phase), 8.0f);
		const float Env = FMath::Min(1.0f, T / 0.3f) * FMath::Min(1.0f, (2.2f - T) / 0.5f);
		B[i] = LP.Process(Stick * 2.0f - 0.2f, 1500.0f) * Env;
	}
	AddPatter(B, 0.3f, 2.0f, 30, 2600.0f, 0.18f, Seed + 1);
	Normalize(B, 0.42f);
	return B;
}

FBuffer UMDSynth::Collapse(float Size, int32 Seed)
{
	const float Len = 4.5f + Size;
	FBuffer B = Make(Len);
	AddRumble(B, 0.0f, Len - 0.2f, 220.0f, 40.0f, 1.3f + 0.4f * Size, 1.3f, Seed);
	AddRumble(B, 0.6f, Len - 0.8f, 520.0f, 55.0f, 0.8f, 0.8f, Seed + 1);
	AddPatter(B, 0.3f, Len - 1.0f, 120, 2400.0f, 0.45f, Seed + 2);
	AddEcho(B, 0.3f, 0.3f, 300.0f);
	for (float& V : B) { V = Sat(V * 1.5f); }
	Normalize(B, 0.95f);
	return B;
}

FBuffer UMDSynth::Hit(int32 Seed)
{
	FBuffer B = Make(0.6f);
	AddRumble(B, 0.0f, 0.5f, 900.0f, 110.0f, 0.08f, 1.0f, Seed);
	Normalize(B, 0.6f);
	return B;
}

FBuffer UMDSynth::Horns()
{
	FBuffer B = Make(4.6f);
	// Relief army: two horn calls answering, then the held chord.
	AddChord(B, 0.0f, 0.9f, { 174.6f, 261.6f }, 0.35f);
	AddChord(B, 0.8f, 0.9f, { 196.0f, 293.7f }, 0.35f);
	AddChord(B, 1.7f, 2.8f, { 174.6f, 220.0f, 261.6f, 349.2f }, 0.38f);
	AddEcho(B, 0.45f, 0.35f, 900.0f);
	Normalize(B, 0.62f);
	return B;
}

FBuffer UMDSynth::Toll()
{
	FBuffer B = Make(5.0f);
	AddBell(B, 0.0f, 110.0f, 3.0f, 1.0f);
	AddBell(B, 2.2f, 110.0f, 2.6f, 0.8f);
	AddRumble(B, 0.0f, 2.0f, 200.0f, 45.0f, 0.8f, 0.4f, 31);
	Normalize(B, 0.6f);
	return B;
}

FBuffer UMDSynth::SiegeBed(float Seconds, int32 Seed)
{
	FRandomStream R(Seed);
	FBuffer B = Make(Seconds);
	FOnePole LP1, LP2;
	for (int32 i = 0; i < B.Num(); ++i)
	{
		const float T = TimeOf(i);
		const float Gust = 0.5f + 0.5f * FMath::Sin(UE_TWO_PI * T * 2.0f / Seconds) * FMath::Sin(UE_TWO_PI * T * 3.0f / Seconds + 0.7f);
		B[i] = LP2.Process(LP1.Process(R.FRandRange(-1, 1), 280.0f + 420.0f * Gust), 520.0f) * (0.35f + 0.5f * Gust);
	}
	// Distant war drums: a slow uneven beat, low-passed (far beyond the walls).
	const float Beat = 0.75f;
	int32 k = 0;
	for (float T0 = 0.2f; T0 < Seconds - 0.6f; T0 += Beat, ++k)
	{
		if (k % 4 == 3) { continue; }
		FBuffer Drum = Make(0.5f);
		AddRumble(Drum, 0.0f, 0.45f, 180.0f, 58.0f, 0.12f, (k % 4 == 0) ? 0.5f : 0.3f, Seed + k);
		const int32 S = FMath::RoundToInt(T0 * SampleRate);
		for (int32 i = 0; i < Drum.Num() && S + i < B.Num(); ++i) { B[S + i] += Drum[i] * 0.5f; }
	}
	LoopFade(B, 0.5f);
	Normalize(B, 0.32f);
	return B;
}

FBuffer UMDSynth::MusicPad(float Seconds, int32 Seed)
{
	FRandomStream R(Seed);
	FBuffer B = Make(Seconds);
	// Root, third, fifth per chord (Hz); a low root an octave down under each.
	const float Chords[4][3] = { { 146.83f, 174.61f, 220.00f }, { 116.54f, 146.83f, 174.61f }, { 130.81f, 164.81f, 196.00f }, { 146.83f, 174.61f, 220.00f } };
	const float Bar = Seconds / 4.0f;
	FOnePole LP;
	for (int32 i = 0; i < B.Num(); ++i)
	{
		const float T = TimeOf(i);
		float S = 0.0f;
		for (int32 c = 0; c < 4; ++c)
		{
			const float D = T - c * Bar;
			const float W = FMath::SmoothStep(-0.6f, 1.4f, D) * (1.0f - FMath::SmoothStep(Bar - 0.4f, Bar + 1.2f, D));
			if (W <= 0.001f)
			{
				continue;
			}
			for (int32 n = 0; n < 4; ++n)
			{
				const float F = n < 3 ? Chords[c][n] : Chords[c][0] * 0.5f;
				for (int32 d = -1; d <= 1; d += 2)
				{
					const float Fd = F * (1.0f + d * 0.0025f);
					const float Ph = UE_TWO_PI * Fd * T;
					S += W * (FMath::Sin(Ph) + 0.35f * FMath::Sin(2.0f * Ph) + 0.12f * FMath::Sin(3.0f * Ph)) * (n == 3 ? 0.8f : 0.5f);
				}
			}
		}
		// Slow breathing swell so the pad never sits still.
		const float Swell = 0.8f + 0.2f * FMath::Sin(UE_TWO_PI * T / Bar);
		B[i] = LP.Process(S * Swell + R.FRandRange(-0.01f, 0.01f), 1100.0f);
	}
	LoopFade(B, 0.4f);
	Normalize(B, 0.3f);
	return B;
}

FBuffer UMDSynth::MusicPulse(float Seconds, int32 Seed)
{
	FBuffer B = Make(Seconds);
	const float Beat = Seconds / 24.0f; // 90 bpm over a 16 s loop
	for (int32 k = 0; k < 24; ++k)
	{
		const float T0 = k * Beat;
		const bool bDown = k % 4 == 0;
		const bool bTap = k % 2 == 1;
		FBuffer Hit = Make(0.45f);
		if (bTap)
		{
			AddRumble(Hit, 0.0f, 0.12f, 1800.0f, 210.0f, 0.04f, 0.18f, Seed + k);
		}
		else
		{
			AddRumble(Hit, 0.0f, 0.4f, 260.0f, bDown ? 62.0f : 74.0f, 0.1f, bDown ? 0.6f : 0.38f, Seed + k);
		}
		const int32 S = FMath::RoundToInt(T0 * SampleRate);
		for (int32 i = 0; i < Hit.Num(); ++i)
		{
			B[(S + i) % B.Num()] += Hit[i];
		}
	}
	Normalize(B, 0.34f);
	return B;
}

// ---------------------------------------------------------------------------------------------
// Playback
// ---------------------------------------------------------------------------------------------

namespace
{
	TArray<int16> ToPCM(const FBuffer& Samples, float Volume)
	{
		TArray<int16> PCM;
		PCM.SetNumUninitialized(Samples.Num());
		for (int32 i = 0; i < Samples.Num(); ++i)
		{
			PCM[i] = static_cast<int16>(FMath::Clamp(Samples[i] * Volume, -1.0f, 1.0f) * 32000.0f);
		}
		return PCM;
	}

	UWorld* WorldOf(const UObject* Ctx)
	{
		UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(Ctx, EGetWorldErrorMode::ReturnNull) : nullptr;
		return (World && World->GetAudioDeviceRaw()) ? World : nullptr;
	}
}

UAudioComponent* UMDSynth::Play(const UObject* WorldContext, const FBuffer& Samples, float Volume)
{
	UWorld* World = WorldOf(WorldContext);
	if (!World || Samples.Num() == 0)
	{
		return nullptr;
	}
	const TArray<int16> PCM = ToPCM(Samples, 1.0f);
	USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(GetTransientPackage());
	Wave->SetSampleRate(SampleRate);
	Wave->NumChannels = 1;
	Wave->Duration = static_cast<float>(Samples.Num()) / SampleRate;
	Wave->SoundGroup = SOUNDGROUP_Default;
	Wave->bLooping = false;
	Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()), PCM.Num() * sizeof(int16));
	UAudioComponent* Comp = UGameplayStatics::SpawnSound2D(World, Wave, Volume, 1.0f, 0.0f, nullptr, false, true);
	if (!Comp)
	{
		return nullptr;
	}
	TWeakObjectPtr<UAudioComponent> Weak(Comp);
	FTimerHandle Handle;
	World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda([Weak]() { if (Weak.IsValid()) { Weak->Stop(); } }), Wave->Duration + 0.1f, false);
	return Comp;
}

UAudioComponent* UMDSynth::PlayLoop(const UObject* WorldContext, const FBuffer& Samples, float Volume)
{
	UWorld* World = WorldOf(WorldContext);
	if (!World || Samples.Num() == 0)
	{
		return nullptr;
	}
	TSharedRef<TArray<int16>> PCM = MakeShared<TArray<int16>>(ToPCM(Samples, 1.0f));
	USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(GetTransientPackage());
	Wave->SetSampleRate(SampleRate);
	Wave->NumChannels = 1;
	Wave->Duration = INDEFINITELY_LOOPING_DURATION;
	Wave->SoundGroup = SOUNDGROUP_Default;
	Wave->bLooping = false;
	Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM->GetData()), PCM->Num() * sizeof(int16));
	Wave->OnSoundWaveProceduralUnderflow.BindLambda([PCM](USoundWaveProcedural* InWave, int32 SamplesRequired)
	{
		InWave->QueueAudio(reinterpret_cast<const uint8*>(PCM->GetData()), PCM->Num() * sizeof(int16));
	});
	return UGameplayStatics::SpawnSound2D(World, Wave, Volume, 1.0f, 0.0f, nullptr, false, true);
}

bool UMDSynth::SaveWav(const FString& Path, const FBuffer& Samples)
{
	const TArray<int16> PCM = ToPCM(Samples, 1.0f);
	TArray<uint8> Out;
	auto U32 = [&Out](uint32 V) { Out.Append(reinterpret_cast<const uint8*>(&V), 4); };
	auto U16 = [&Out](uint16 V) { Out.Append(reinterpret_cast<const uint8*>(&V), 2); };
	const uint32 DataBytes = PCM.Num() * 2;
	Out.Append(reinterpret_cast<const uint8*>("RIFF"), 4); U32(36 + DataBytes);
	Out.Append(reinterpret_cast<const uint8*>("WAVE"), 4);
	Out.Append(reinterpret_cast<const uint8*>("fmt "), 4); U32(16); U16(1); U16(1); U32(SampleRate); U32(SampleRate * 2); U16(2); U16(16);
	Out.Append(reinterpret_cast<const uint8*>("data"), 4); U32(DataBytes);
	Out.Append(reinterpret_cast<const uint8*>(PCM.GetData()), DataBytes);
	return FFileHelper::SaveArrayToFile(Out, *Path);
}

void UMDSynth::ExportAll(const FString& Directory)
{
	IFileManager::Get().MakeDirectory(*Directory, true);
	const TArray<TPair<FString, FBuffer>> All = {
		{ TEXT("UMD_Countdown_Drum"), CountdownDrum(false) },
		{ TEXT("UMD_Countdown_Go"), CountdownDrum(true) },
		{ TEXT("UMD_Footstep"), Footstep(1) },
		{ TEXT("UMD_Bowl_Set"), BowlSet(2) },
		{ TEXT("UMD_Bowl_Lift"), BowlLift(3) },
		{ TEXT("UMD_Ring_Ping"), RingPing(0) },
		{ TEXT("UMD_Water_Shimmer_Loop"), WaterShimmer(6.0f, 4) },
		{ TEXT("UMD_Dig_Stroke"), DigStroke(5) },
		{ TEXT("UMD_Cave_In"), CaveIn(6) },
		{ TEXT("UMD_Dig_Miss"), MissThump(7) },
		{ TEXT("UMD_Stone_Whistle"), StoneWhistle(1.8f) },
		{ TEXT("UMD_Stone_Impact"), StoneImpact(8) },
		{ TEXT("UMD_Supports_Creak"), Creak(9) },
		{ TEXT("UMD_Wall_Collapse"), Collapse(1.0f, 10) },
		{ TEXT("UMD_Keep_Collapse"), Collapse(2.0f, 11) },
		{ TEXT("UMD_Knockdown_Hit"), Hit(12) },
		{ TEXT("UMD_Relief_Horns"), Horns() },
		{ TEXT("UMD_Defeat_Toll"), Toll() },
		{ TEXT("UMD_Siege_Ambience_Loop"), SiegeBed(14.0f, 13) },
		{ TEXT("UMD_Music_Pad_Loop"), MusicPad(16.0f, 5) },
		{ TEXT("UMD_Music_Pulse_Loop"), MusicPulse(16.0f, 9) },
	};
	for (const TPair<FString, FBuffer>& Pair : All)
	{
		const FString File = Directory / (Pair.Key + TEXT(".wav"));
		UE_LOG(LogUMD, Log, TEXT("[UMD] Audio export %s %s"), *File, SaveWav(File, Pair.Value) ? TEXT("ok") : TEXT("FAILED"));
	}
}
