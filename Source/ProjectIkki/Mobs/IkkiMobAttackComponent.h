#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiMobSettings.h"
#include "IkkiMobAttackComponent.generated.h"

class APawn;

/**
 * Sur un mob : choisit qui il attaque (selon son comportement) et tire (selon son attaque, Data/Attaques.csv).
 * Serveur : choisit la cible, décide des tirs et valide les touches. Chaque machine fait voler les tirs
 * (AIkkiMobShot) ; c'est la machine du joueur visé qui dit s'il est touché : l'esquive vue sur son écran compte.
 */
UCLASS(ClassGroup = (Ikki))
class PROJECTIKKI_API UIkkiMobAttackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiMobAttackComponent();

	/** Serveur : fiche du mob (comportement et attaque). */
	void Setup(const FIkkiMobSettings& InSettings);

	/** Serveur : le mob a été touché par cet acteur (un mob qui riposte le prend pour cible). */
	void NotifyDamaged(AActor* DamageInstigator);

	/** Serveur : provoqué, il attaque cet avion et pas un autre pendant Duration secondes. Sans effet sur un mob pacifique ou fuyard. */
	void Taunt(APawn& Taunter, float Duration);

	/** Serveur : oublie la cible (mob abattu). */
	void ClearTarget();

	/** Serveur : la machine du joueur dit que ce tir l'a touché. Vérifie puis retire la vie. */
	void ConfirmHit(int32 ShotId, APawn* Victim);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	bool CanAttack(const APawn* Pawn) const;
	APawn* FindNearestPlayer() const;
	void UpdateTarget();
	void Fire(APawn& Victim);
	bool IsCharging() const;

	/** Tous les machines : un tir part (chacune le fait voler). */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastFire(FVector_NetQuantize Start, FVector_NetQuantize Velocity, int32 ShotId, APawn* Victim);

	/** Toutes les machines : le mob lui-même part (KAMIKAZE). Fiable : sans ce message, il resterait sur place chez un joueur. */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastCharge(FVector_NetQuantize Start, FVector_NetQuantize Velocity, int32 ShotId, APawn* Victim);

	/** Cible actuelle, recopiée : la flèche rouge du HUD chez le joueur visé. */
	UPROPERTY(Replicated)
	TObjectPtr<APawn> Target;

	/** Copie serveur de l'attaque (portée, dégâts...) ; les tirs portent le reste. */
	UPROPERTY(Replicated)
	FIkkiMobAttack Attack;

	EIkkiMobTemper Temper = EIkkiMobTemper::Peaceful;
	float FireCooldown = 0.f;
	/** Provoqué jusqu'à cette heure (temps du monde) : il ne lâche pas sa cible, même loin. */
	double TauntEndTime = 0.0;
	FVector LastTargetLocation = FVector::ZeroVector;
	FVector TargetVelocity = FVector::ZeroVector;
	float ThinkTime = 0.f;

	struct FPendingShot
	{
		TWeakObjectPtr<APawn> Victim;
		float FireTime = 0.f;
	};
	/** Serveur : tirs en vol, pour valider les touches annoncées. */
	TMap<int32, FPendingShot> PendingShots;
	int32 NextShotId = 0;
};
