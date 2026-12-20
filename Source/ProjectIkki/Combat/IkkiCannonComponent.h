#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiCannonSettings.h"
#include "IkkiCannonComponent.generated.h"

class UIkkiAimComponent;

/** Une traînée de balle à afficher (en coordonnées du monde). */
struct FIkkiTracer
{
	FVector Start;
	FVector End;
	float TimeLeft;
};

/**
 * Canon (clic gauche maintenu) : tire en rafale. Visée arcade : chaque balle touche à coup sûr
 * la cible ciblée (Maj) si elle est dans le cercle de visée et à portée, sinon elle se perd.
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

	void SetTriggerHeld(bool bHeld);

	const TArray<FIkkiTracer>& GetTracers() const { return Tracers; }

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void FireOnce();

	TWeakObjectPtr<UIkkiAimComponent> Aim;
	TArray<FIkkiTracer> Tracers;
	bool bTriggerHeld = false;
	float Cooldown = 0.f;
};
