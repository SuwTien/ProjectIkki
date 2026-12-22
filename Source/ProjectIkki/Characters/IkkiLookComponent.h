#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiLookComponent.generated.h"

DECLARE_MULTICAST_DELEGATE(FIkkiOnLookChanged);

/**
 * Apparence choisie du personnage de la ville : le joueur annonce au serveur celle de son personnage,
 * le serveur la vérifie et la recopie à tous. Ne dessine rien : AIkkiTownCharacter l'affiche.
 */
UCLASS(ClassGroup = (Ikki))
class PROJECTIKKI_API UIkkiLookComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiLookComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Id de Personnages.csv ; None tant qu'il n'est pas connu. */
	FName GetLookId() const { return LookId; }

	/** Change l'apparence sur cette machine (et chez tous si c'est le serveur). */
	void SetLookId(FName NewLookId);

	FIkkiOnLookChanged OnChanged;

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UFUNCTION(Server, Reliable)
	void ServerSetLookId(FName NewLookId);

	UFUNCTION()
	void OnRep_LookId();

	UPROPERTY(ReplicatedUsing = OnRep_LookId)
	FName LookId;
};
