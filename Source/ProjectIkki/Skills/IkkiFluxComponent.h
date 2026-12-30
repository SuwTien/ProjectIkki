#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiFluxComponent.generated.h"

/**
 * Sur l'avion : la jauge de Flux que les compétences consomment. Sa taille (avion + points du pilote)
 * et sa recharge viennent de la fiche de l'avion (UIkkiLoadoutComponent). Le serveur la tient (recharge, dépense) ; le pilote la reçoit pour son HUD.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiFluxComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiFluxComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	float GetFlux() const { return Flux; }
	float GetMaxFlux() const;

	/** Serveur : retire ce Flux s'il y en a assez. */
	bool TryConsume(float Amount);

	/** Serveur : rend du Flux, sans dépasser la jauge. */
	void Give(float Amount);

	/** Serveur : remet la jauge à cette part (0 à 1), celle qu'elle avait sur la map d'avant. */
	void RestoreRatio(float Ratio);

private:
	/** Flux restant (le serveur le tient, le pilote le reçoit). */
	UPROPERTY(Replicated)
	float Flux = 0.f;

	/** Part de la jauge au départ. */
	float StartRatio = 1.f;

	/** La jauge est remplie à StartRatio la première fois qu'on connaît sa taille. */
	bool bFilled = false;
};
