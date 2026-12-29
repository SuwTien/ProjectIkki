#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Data/IkkiEngineFlameSettings.h"
#include "Data/IkkiHullDefinition.h"
#include "IkkiEngineFlameComponent.generated.h"

class UIkkiBoostComponent;
class UIkkiFlightComponent;
class UIkkiHullComponent;

/**
 * Flammes des réacteurs, à attacher à la coque (UIkkiHullComponent) : la même pour les avions et les mobs volants.
 * Une instance de cône par réacteur de la coque (Data/Reacteurs.csv). Sur un avion, la longueur suit la vitesse
 * réellement parcourue : elle marche aussi chez les autres joueurs, sans rien envoyer sur le réseau.
 * Sur un mob, elle est fixe et ne coûte aucun calcul par image. Visuel seulement.
 */
UCLASS(ClassGroup = (Ikki))
class PROJECTIKKI_API UIkkiEngineFlameComponent : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	UIkkiEngineFlameComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiEngineFlameSettings Settings;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** Refait les flammes pour la coque affichée. */
	void Rebuild();
	void ApplyLength();
	float GetWantedLength(float ForwardSpeed) const;

	TWeakObjectPtr<UIkkiHullComponent> Hull;
	TWeakObjectPtr<UIkkiFlightComponent> Flight;
	TWeakObjectPtr<UIkkiBoostComponent> Boost;

	TArray<FIkkiEngineNozzle> Nozzles;
	FVector LastLocation = FVector::ZeroVector;
	/** Longueur affichée, en largeurs de réacteur. */
	float Length = 0.f;
};
