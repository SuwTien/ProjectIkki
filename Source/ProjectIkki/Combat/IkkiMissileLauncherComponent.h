#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiMissileSettings.h"
#include "Data/IkkiSupply.h"
#include "IkkiMissileLauncherComponent.generated.h"

class UIkkiAimComponent;

/**
 * Lance-missiles (clic droit) : tire un missile s'il est rechargé. Le missile suit la cible
 * ciblée (Maj) si elle est dans son angle d'acquisition au moment du tir, sinon il part tout droit.
 * Arme non guidée (roquettes du Tank) : il faut une cible dans l'angle pour tirer, et le tir va droit vers l'endroit où elle est.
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

	/** Vrai si l'arme ne peut pas tirer faute de cible : non guidée, sans cible à viser ni bombardement actif. */
	bool IsMissingTarget() const;

	/** Recharge restante, en secondes (0 = prêt). */
	float GetCooldownLeft() const { return CooldownLeft; }

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** Un tir : toutes les munitions que l'arme lance en une fois, ou une salve si un bombardement est actif (UIkkiBombingComponent). Faux si la cible manque. */
	bool FireVolley();
	/** Un missile, décalé sur le côté de SideOffset cm. */
	void LaunchMissile(float SideOffset);

	TWeakObjectPtr<UIkkiAimComponent> Aim;
	float CooldownLeft = 0.f;
	/** Tirs de cet appui encore à faire, et temps avant le prochain. */
	int32 VolleysLeft = 0;
	float VolleyDelayLeft = 0.f;
};
