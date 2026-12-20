#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiAimSettings.h"
#include "IkkiAimComponent.generated.h"

class UIkkiTargetableComponent;

/**
 * Visée arcade : cherche la cible la plus proche dans le cône central (centre de l'écran) et à portée.
 * Ne dessine rien (le HUD lit le résultat) ; le calcul ne dépend pas de l'écran, pour pouvoir
 * être refait par le serveur plus tard.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiAimComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiAimSettings Settings;

	/** Cible visée depuis ce point de vue (caméra), ou nullptr. */
	UIkkiTargetableComponent* FindAimedTarget(const FVector& ViewLocation, const FVector& ViewDirection) const;
};
