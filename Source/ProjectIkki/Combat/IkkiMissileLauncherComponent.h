#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiMissileSettings.h"
#include "IkkiMissileLauncherComponent.generated.h"

class UIkkiAimComponent;

/**
 * Lance-missiles (clic droit) : tire un missile s'il est rechargé. Le missile suit la cible
 * ciblée (Maj) si elle est dans le cercle de visée au moment du tir, sinon il part tout droit.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiMissileLauncherComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiMissileLauncherComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiMissileSettings Settings;

	void Fire();

	/** Vrai si un missile tiré maintenant suivrait la cible verrouillée (dans le cercle et à portée des missiles). */
	bool CanGuideToLockedTarget() const;

	/** Recharge restante, en secondes (0 = prêt). */
	float GetCooldownLeft() const { return CooldownLeft; }

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	TWeakObjectPtr<UIkkiAimComponent> Aim;
	float CooldownLeft = 0.f;
};
