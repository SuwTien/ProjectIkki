#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiMobAttack.h"
#include "GameFramework/Actor.h"
#include "IkkiMobShot.generated.h"

class APawn;
class UStaticMeshComponent;
class UIkkiMobAttackComponent;
class AIkkiMob;

/**
 * Tir d'un mob : boule (BOULE) en ligne droite, missile (MISSILE) qui vire vers l'avion, ou la charge du mob lui-même (KAMIKAZE : tir invisible que le mob suit, AIkkiMob::StartCharge). Propre à chaque machine
 * (pas recopiée) : toutes la font partir au même endroit. Seule la machine du joueur visé regarde si elle le touche :
 * un virage, l'évasion, ou un tonneau contre un missile ou un kamikaze, et le tir passe. La touche est annoncée au serveur (UIkkiMobShotReceiverComponent).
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
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	/** Machine du joueur visé : vrai si la boule l'atteint (évasion, et tonneau contre un tir qui vire). */
	bool HitsVictim();

	/** Tête chercheuse : tourne la vitesse vers l'avion, au plus TurnRate degrés/s ; décroche sur un tonneau tout près. */
	void Steer(float DeltaSeconds);

	/** Forme et couleur selon la brique (kamikaze : invisible, c'est le mob qu'on voit). */
	void ApplyLook(EIkkiMobAttackType Type);

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UStaticMeshComponent> Ball;

	FVector Velocity = FVector::ZeroVector;
	float HitRadius = 0.f;
	float TurnRate = 0.f;
	/** Le missile a perdu l'avion (tonneau) : il continue tout droit. */
	bool bLost = false;
	/** Évasion tirée au sort (une fois) : le tir passe à travers. */
	bool bEvasionRolled = false;
	bool bEvaded = false;
	int32 ShotId = 0;
	TWeakObjectPtr<UIkkiMobAttackComponent> Source;
	TWeakObjectPtr<APawn> Victim;
	/** Kamikaze : le mob qui suit ce tir. */
	TWeakObjectPtr<AIkkiMob> ChargingMob;
};
