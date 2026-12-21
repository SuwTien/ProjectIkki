#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiMobAttack.h"
#include "GameFramework/Actor.h"
#include "IkkiMobShot.generated.h"

class APawn;
class UStaticMeshComponent;
class UIkkiMobAttackComponent;

/**
 * Tir d'un mob (brique BOULE) : une boule lente et lumineuse qui file en ligne droite. Propre à chaque machine
 * (pas recopiée) : toutes la font partir au même endroit. Seule la machine du joueur visé regarde si elle le touche :
 * un tonneau à ce moment-là, ou un virage, et elle passe. La touche est annoncée au serveur (UIkkiMobShotReceiverComponent).
 */
UCLASS()
class PROJECTIKKI_API AIkkiMobShot : public AActor
{
	GENERATED_BODY()

public:
	AIkkiMobShot();

	static void Launch(UWorld* World, const FVector& Start, const FVector& InVelocity, const FIkkiMobAttack& Attack,
		UIkkiMobAttackComponent* InSource, int32 InShotId, APawn* InVictim);

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	/** Machine du joueur visé : vrai si la boule l'atteint (et qu'il n'est pas en plein tonneau). */
	bool HitsVictim() const;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UStaticMeshComponent> Ball;

	FVector Velocity = FVector::ZeroVector;
	float HitRadius = 0.f;
	int32 ShotId = 0;
	TWeakObjectPtr<UIkkiMobAttackComponent> Source;
	TWeakObjectPtr<APawn> Victim;
};
