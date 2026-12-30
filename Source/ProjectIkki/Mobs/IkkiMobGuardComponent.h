#pragma once

#include "CoreMinimal.h"
#include "Combat/IkkiLevelGapRules.h"
#include "Components/ActorComponent.h"
#include "IkkiMobGuardComponent.generated.h"

/**
 * Sur un mob : ce qui le protège des tirs d'un joueur, selon son évasion (Data/Mobs.csv) et leur écart de niveau
 * (UIkkiLevelGapRules). Lu par IkkiHitRoll (toucher) et UIkkiHealthComponent (dégâts). Sa défense est dans sa vie,
 * comme celle d'un avion. Mêmes valeurs sur toutes les machines : le tireur tire ses touches chez lui.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiMobGuardComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiMobGuardComponent();

	/** Chaque machine, au début : Level = 0 pour un mob sans niveau (pas d'écart) ; Evasion en %. */
	void Setup(int32 InLevel, float InEvasion);

	/** Effet de l'écart de niveau entre Target et Shooter ; rien si Target n'est pas un mob ou si Shooter n'est pas un joueur. */
	static FIkkiLevelGapEffect GetLevelGapEffect(const AActor& Target, const AActor* Shooter);

	/** Évasion de la fiche du mob, en % ; 0 pour un joueur. */
	static float GetEvasion(const AActor& Target);

private:
	int32 Level = 0;
	float Evasion = 0.f;
};
