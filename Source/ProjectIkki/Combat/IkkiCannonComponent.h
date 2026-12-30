#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiCannonSettings.h"
#include "Data/IkkiSupply.h"
#include "Engine/NetSerialization.h"
#include "IkkiCannonComponent.generated.h"

class UIkkiAimComponent;
class UIkkiTurretComponent;

/** Une traînée de balle à afficher (en coordonnées du monde). */
struct FIkkiTracer
{
	FVector Start;
	FVector End;
	float TimeLeft;
};

/**
 * Canon (clic gauche maintenu) : tire en rafale. Visée arcade : si la cible ciblée (Maj) est
 * dans le cercle de visée, chaque balle est tirée au sort (IkkiHitRoll) ; sinon elle se perd.
 * Jusqu'à la portée du canon, la précision est entière ; plus loin, elle baisse avec la distance, jusqu'à la portée canon du radar (Ced).
 * En mode tourelle (UIkkiTurretComponent), les balles partent de la tourelle et ne touchent que si elle a fini de tourner vers le viseur.
 * Aucun calcul de trajectoire. Les traînées sont gardées pour le HUD.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiCannonComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiCannonComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiCannonSettings Settings;

	/** Balles restantes, comptées chez le pilote ; se rachètent en ville. */
	FIkkiAmmo Ammo;

	void SetTriggerHeld(bool bHeld);

	const TArray<FIkkiTracer>& GetTracers() const { return Tracers; }

	/** Vrai si une balle tirée maintenant a une chance de toucher : cible verrouillée dans le cercle, à portée canon du radar, et pas trop loin pour la précision du canon. */
	bool CanHitLockedTarget() const;

	/** Vrai si en plus la cible est à portée du canon : précision entière. */
	bool IsLockedTargetInCannonRange() const;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void FireOnce();

	/** Distance de la cible verrouillée, en cm (0 sans cible), et chance de la toucher à cette distance, en %, avant son évasion. */
	float GetLockedTargetDistance() const;
	float GetHitChanceAtLockedTarget() const;

	void AddTracerTo(AActor* HitActor, const FVector& MissEnd);
	FVector GetMuzzle() const;
	bool IsTurretOn() const;
	/** Serveur : la balle touche ; dégâts, et XP de maîtrise du tireur. */
	void ApplyHit(AActor& HitActor);
	/** Dégâts d'une balle, tous bonus compris. */
	float GetShotDamage() const;

	/** Tireur vers serveur, à chaque balle : le serveur vérifie, applique les dégâts et montre la balle aux autres. */
	UFUNCTION(Server, Reliable)
	void ServerFire(AActor* HitActor, FVector_NetQuantize MissEnd);

	/** Serveur vers tous : afficher la balle (le tireur l'a déjà affichée). */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastShot(AActor* HitActor, FVector_NetQuantize MissEnd);

	/** Le serveur accepte une touche si la cible est à portée canon du radar du tireur, avec une marge pour le retard du réseau. */
	bool IsPlausibleHit(const AActor* HitActor) const;

	TWeakObjectPtr<UIkkiAimComponent> Aim;
	TWeakObjectPtr<UIkkiTurretComponent> Turret;
	TArray<FIkkiTracer> Tracers;
	bool bTriggerHeld = false;
	float Cooldown = 0.f;
};
