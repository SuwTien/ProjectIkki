#include "Audio/IkkiSampleWave.h"

namespace
{
	/** Fondu d'un coup coupé par le suivant, en échantillons (environ 10 ms). */
	constexpr int32 SampleWaveCutFade = 441;
}

void UIkkiSampleWave::Setup(const TSharedRef<const FIkkiSample, ESPMode::ThreadSafe>& InSample, bool bInLoop)
{
	Sample = InSample;
	bLoop = bInLoop;
	Position = bLoop ? 0 : INDEX_NONE;

	SetSampleRate(InSample->SampleRate);
	NumChannels = 1;
	Duration = INDEFINITELY_LOOPING_DURATION;
	bLooping = true;
	// Volume à zéro (boost relâché) : le moteur ne doit pas arrêter le son, il ne repartirait pas.
	VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
}

int32 UIkkiSampleWave::ReadAt(int32 At) const
{
	return Sample->Samples.IsValidIndex(At) ? Sample->Samples[At] : 0;
}

int32 UIkkiSampleWave::OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples)
{
	OutAudio.Reset();
	OutAudio.AddZeroed(NumSamples * sizeof(int16));
	if (!Sample.IsValid() || Sample->Samples.IsEmpty())
	{
		return NumSamples;
	}

	const uint32 Restarts = RestartCount.load();
	if (Restarts != SeenRestarts)
	{
		SeenRestarts = Restarts;
		OldPosition = Position;
		OldLeft = Position >= 0 ? SampleWaveCutFade : 0;
		Position = 0;
	}

	int16* Out = reinterpret_cast<int16*>(OutAudio.GetData());
	for (int32 Index = 0; Index < NumSamples && Position >= 0; ++Index)
	{
		int32 Value = ReadAt(Position);
		if (OldLeft > 0)
		{
			Value += ReadAt(OldPosition++) * OldLeft / SampleWaveCutFade;
			--OldLeft;
		}
		Out[Index] = static_cast<int16>(FMath::Clamp<int32>(Value, MIN_int16, MAX_int16));

		if (++Position >= Sample->Samples.Num())
		{
			Position = bLoop ? 0 : INDEX_NONE;
		}
	}
	return NumSamples;
}
