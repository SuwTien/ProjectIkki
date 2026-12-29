#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiFormationFlightSettings.h"
#include "IkkiFormationFlightComponent.generated.h"

class APawn;
class UIkkiNetSyncComponent;

/** Où doit être l'avion à cette image pour tenir sa place. */
struct FIkkiFormationStep
{
	FVector Location = FVector::ZeroVector;
	FQuat Rotation = FQuat::Identity;
	/** Inclinaison du chef dans les virages. */
	float Bank = 0.f;
	/** Nez du modèle du chef, levé ou baissé. */
	float Pitch = 0.f;
	/** Nez du modèle du chef, tourné vers le côté du virage. */
	float Yaw = 0.f;
};

/**
 * Vol en formation : l'avion se fixe sur le chef et reproduit ses mouvements, à sa place dans le V.
 * Ne déplace rien : il donne la place à tenir, et UIkkiFlightComponent y va.
 * Ne concerne que la machine du pilote : les autres voient sa position par le réseau, comme d'habitude.
 */
UCLASS(ClassGroup = (Ikki))
class PROJECTIKKI_API UIkkiFormationFlightComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiFormationFlightSettings Settings;

	/** Touche : s'accroche au chef, ou se décroche. Un message dit pourquoi si ce n'est pas possible. */
	void Toggle();

	void Stop();
	bool IsFollowing() const { return bFollowing; }

	/** Place à tenir ; faux si l'on ne suit pas (ou plus) le chef. Appelé une fois par image par le vol. */
	bool ComputeStep(float DeltaTime, FIkkiFormationStep& OutStep);

private:
	/** Avion du chef s'il peut être suivi, sinon nul, et pourquoi. */
	APawn* FindLeaderPawn(FString& OutProblem) const;
	/** Sa place par rapport au chef, dans le repère du chef : un V, un membre à droite, un à gauche. */
	FVector GetSlotOffset() const;
	/** Le vol de cet avion se calcule après que celui du chef a bougé à l'écran. */
	void SetLeaderSync(UIkkiNetSyncComponent* NewSync);
	void Tell(const FString& Text) const;

	bool bFollowing = false;
	/** Part de l'orientation du chef déjà prise (0 à 1). */
	float Alignment = 0.f;
	FVector LastTarget = FVector::ZeroVector;
	FVector LastLeaderLocation = FVector::ZeroVector;
	FQuat LastLeaderRotation = FQuat::Identity;
	TWeakObjectPtr<APawn> Leader;
	TWeakObjectPtr<UIkkiNetSyncComponent> LeaderSync;
};
