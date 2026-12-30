#pragma once

#include "CoreMinimal.h"
#include "Combat/IkkiShotSource.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiMineSettings.h"
#include "Engine/NetSerialization.h"
#include "IkkiMineLayerComponent.generated.h"

struct FIkkiSkillDefinition;

/** Pose les mines du Bombardier (compétence MINES) derrière l'avion. Le serveur décide où ; chaque machine crée ses copies. */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiMineLayerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiMineLayerComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiMineSettings Settings;

	/** Serveur : lâche les mines de cette compétence. */
	void Lay(const FIkkiSkillDefinition& Skill);

private:
	/** Fiable : ces copies décident des touches (UIkkiMissileHitComponent). */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastLay(const FIkkiShotSource& Source, FVector_NetQuantize Location, FRotator Rotation);

	uint8 NextSalvo = 0;
};
