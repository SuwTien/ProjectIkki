#pragma once

#include "CoreMinimal.h"
#include "Mobs/IkkiMob.h"
#include "IkkiFlyingMob.generated.h"

class UIkkiEngineFlameComponent;
class UIkkiHullComponent;

/**
 * Mob volant : se balade au-dessus du relief (IkkiMobWander). Montre le modèle 3D de sa fiche,
 * ou une petite silhouette d'avion en blocs s'il n'en a pas (ou si le fichier manque).
 */
UCLASS()
class PROJECTIKKI_API AIkkiFlyingMob : public AIkkiMob
{
	GENERATED_BODY()

public:
	AIkkiFlyingMob();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual FIkkiMobLeg PickNextLeg(const UIkkiTerrainComponent& Ground, const FVector& From, float Now) override;
	virtual FVector PickSpawnPoint(const UIkkiTerrainComponent& Ground) override;

private:
	/** Coque de la fiche (Data/Avions.csv), recopiée aux joueurs. */
	UPROPERTY(Replicated)
	FName HullId;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiHullComponent> Hull;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiEngineFlameComponent> Flame;
};
