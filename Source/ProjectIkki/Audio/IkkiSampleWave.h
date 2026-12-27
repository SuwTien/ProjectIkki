#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include <atomic>
#include "IkkiSampleWave.generated.h"

/** Son lu dans un fichier .wav : 16 bits, mono. Partagé par toutes ses lectures. */
struct FIkkiSample
{
	TArray<int16> Samples;
	int32 SampleRate = 44100;
};

/**
 * Lecture d'un FIkkiSample, en boucle sans couture ou en un coup relancé par Restart().
 * Le moteur demande la suite du son depuis son propre fil : seul Restart() lui parle, par un compteur.
 */
UCLASS()
class PROJECTIKKI_API UIkkiSampleWave : public USoundWaveProcedural
{
	GENERATED_BODY()

public:
	/** À appeler une fois, avant de jouer. En un coup, rien ne s'entend avant Restart(). */
	void Setup(const TSharedRef<const FIkkiSample, ESPMode::ThreadSafe>& InSample, bool bInLoop);

	/** Son en un coup : repart du début, même s'il n'est pas fini. */
	void Restart() { RestartCount.fetch_add(1); }

	virtual int32 OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples) override;

private:
	/** Échantillon à cet endroit ; silence avant le départ et après la fin d'un son en un coup. */
	int32 ReadAt(int32 At) const;

	TSharedPtr<const FIkkiSample, ESPMode::ThreadSafe> Sample;
	bool bLoop = false;
	std::atomic<uint32> RestartCount{0};

	/** Fil audio seulement. Position négative : ne joue pas. */
	uint32 SeenRestarts = 0;
	int32 Position = INDEX_NONE;

	/** Ancienne lecture, fondue en quelques millisecondes quand un coup en coupe un autre (sinon : un clic). */
	int32 OldPosition = INDEX_NONE;
	int32 OldLeft = 0;
};
