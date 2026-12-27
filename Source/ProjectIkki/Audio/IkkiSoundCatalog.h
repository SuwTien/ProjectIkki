#pragma once

#include "CoreMinimal.h"
#include "Audio/IkkiSampleWave.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiSoundCatalog.generated.h"

class UAudioComponent;

/** Un son prêt à jouer : le composant qui le joue, sa lecture, et son volume de Data/Sons.csv. */
USTRUCT()
struct FIkkiSound
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UAudioComponent> Player;

	UPROPERTY()
	TObjectPtr<UIkkiSampleWave> Wave;

	/** Volume de la liste (1 = 100 %). */
	float Volume = 1.f;

	/** Factor : part du volume de la liste, de 0 à 1 (ou un peu plus). Sans effet si le son manque. */
	void SetVolume(float Factor);
	void SetPitch(float Pitch);
	void Restart();
};

/**
 * Sons du jeu, lus dans Data/Sons.csv (Id;Fichier;Volume en %) ; fichiers .wav 16 bits mono dans Data/Sons/.
 * Un son de plus = un fichier et une ligne. Fichier absent : silence, le jeu marche quand même.
 */
UCLASS()
class PROJECTIKKI_API UIkkiSoundCatalog : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/**
	 * Prépare un son sans position (entendu pareil partout), attaché à Owner et déjà lancé, volume à zéro s'il boucle.
	 * bLoop : en boucle ; sinon il attend Restart().
	 */
	FIkkiSound Create(AActor& Owner, FName SoundId, bool bLoop) const;

private:
	struct FEntry
	{
		TSharedPtr<const FIkkiSample, ESPMode::ThreadSafe> Sample;
		float Volume = 1.f;
	};

	TMap<FName, FEntry> Entries;
};
