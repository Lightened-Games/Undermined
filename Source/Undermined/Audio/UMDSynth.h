// Undermined - procedural audio. Every sound in the game is synthesised here at runtime; -UMDExportAudio writes the
// same buffers as WAVs into asset-library/Audio/Generated/Undermined (original work, identical to what plays).

#pragma once

#include "CoreMinimal.h"

class UAudioComponent;

namespace UMDSynth
{
	constexpr int32 SampleRate = 44100;
	using FBuffer = TArray<float>;

	UNDERMINED_API FBuffer CountdownDrum(bool bGo);
	UNDERMINED_API FBuffer Footstep(int32 Seed);
	/** Clay bowl knocked onto flagstones + a slosh. */
	UNDERMINED_API FBuffer BowlSet(int32 Seed);
	/** Lift: a slosh and a soft rising chime. */
	UNDERMINED_API FBuffer BowlLift(int32 Seed);
	/** A reading ring appears: low glassy bell. */
	UNDERMINED_API FBuffer RingPing(int32 Seed);
	/** Loopable water shimmer (gain follows the strongest tremble). */
	UNDERMINED_API FBuffer WaterShimmer(float Seconds, int32 Seed);
	UNDERMINED_API FBuffer DigStroke(int32 Seed);
	UNDERMINED_API FBuffer CaveIn(int32 Seed);
	UNDERMINED_API FBuffer MissThump(int32 Seed);
	UNDERMINED_API FBuffer StoneWhistle(float Seconds);
	UNDERMINED_API FBuffer StoneImpact(int32 Seed);
	/** Timber supports burning and creaking under a structure. */
	UNDERMINED_API FBuffer Creak(int32 Seed);
	UNDERMINED_API FBuffer Collapse(float Size, int32 Seed);
	UNDERMINED_API FBuffer Hit(int32 Seed);
	/** Relief horns (Victory). */
	UNDERMINED_API FBuffer Horns();
	/** Low bell toll (Defeat). */
	UNDERMINED_API FBuffer Toll();
	/** Loopable siege ambience: wind and distant war drums. */
	UNDERMINED_API FBuffer SiegeBed(float Seconds, int32 Seed);
	/** Music bed (2.5.5): a slow D-dorian pad, Dm - Bb - C - Dm, four bars of 4 s; loops seamlessly. */
	UNDERMINED_API FBuffer MusicPad(float Seconds, int32 Seed);
	/** Frame-drum ostinato at 90 bpm (24 beats in 16 s), the tension layer under the pad. */
	UNDERMINED_API FBuffer MusicPulse(float Seconds, int32 Seed);

	/** One-shot 2D playback. */
	UNDERMINED_API UAudioComponent* Play(const UObject* WorldContext, const FBuffer& Samples, float Volume = 1.0f);
	/** Endless loop; change volume on the returned component. */
	UNDERMINED_API UAudioComponent* PlayLoop(const UObject* WorldContext, const FBuffer& Samples, float Volume = 1.0f);

	UNDERMINED_API bool SaveWav(const FString& Path, const FBuffer& Samples);
	UNDERMINED_API void ExportAll(const FString& Directory);
}
