#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiMissileSettings.h"
#include "Data/IkkiSupply.h"
#include "Engine/NetSerialization.h"
#include "IkkiMissileLauncherComponent.generated.h"

class UIkkiAimComponent;

/**
 * Lance-missiles (clic droit) : tire un missile s'il est rechargé. Le missile suit la cible
 * ciblée (Maj) si elle est dans son angle d'acquisition au moment du tir, sinon il part tout droit.
 * Arme non guidée (roquettes du Tank) : avec une cible dans l'angle, chaque missile va droit vers l'endroit où elle est au tir, sans la suivre.
 * En ligne : le pilote voit son missile tout de suite, puis chaque machine en lance une copie.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiMissileLauncherComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiMissileLauncherComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiMissileSettings Settings;

	/** Missiles restants, comptés chez le pilote ; se rachètent en ville. */
	FIkkiAmmo Ammo;

	void Fire();

	/** Départ d'un missile, sous le nez de l'avion, décalé de SideOffset cm vers sa droite. */
	static FVector GetLaunchPoint(const FTransform& Pose, float SideOffset);

	/** Vrai si un missile tiré maintenant viserait la cible verrouillée (dans l'angle d'acquisition, à portée du missile et du radar). */
	bool CanGuideToLockedTarget() const;

	/** Recharge restante, en secondes (0 = prêt). */
	float GetCooldownLeft() const { return CooldownLeft; }

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** Un tir : toutes les munitions que l'arme lance en une fois, ou une salve si un bombardement est actif (UIkkiBombingComponent). */
	void FireVolley();
	/** Un missile, décalé sur le côté de SideOffset cm. */
	void LaunchMissile(float SideOffset);

	/** Pilote vers serveur, à chaque missile : le serveur vérifie d'où il part et le montre à tous. */
	UFUNCTION(Server, Reliable)
	void ServerMissile(FVector_NetQuantize Start, FVector_NetQuantizeNormal Direction, AActor* Target, float Luck);

	/** Serveur vers tous. Fiable : ces copies du missile décident des touches (UIkkiMissileHitComponent). */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastMissile(FVector_NetQuantize Start, FVector_NetQuantizeNormal Direction, AActor* Target, float Luck);

	/** Fait apparaître le missile sur cette machine. */
	void SpawnMissile(const FVector& Start, const FVector& Direction, AActor* Target, float Luck);

	TWeakObjectPtr<UIkkiAimComponent> Aim;
	float CooldownLeft = 0.f;
	/** Tirs de cet appui encore à faire, et temps avant le prochain. */
	int32 VolleysLeft = 0;
	float VolleyDelayLeft = 0.f;
	/** Temps entre deux tirs de cet appui, en s. */
	float VolleyInterval = 0.f;
};
