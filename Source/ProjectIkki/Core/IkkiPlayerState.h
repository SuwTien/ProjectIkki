#pragma once

#include "CoreMinimal.h"
#include "Formation/IkkiFormationMembership.h"
#include "GameFramework/PlayerState.h"
#include "IkkiPlayerState.generated.h"

/**
 * Ce que toutes les machines savent d'un joueur, en ville comme en vol : son nom (Unreal) et sa formation.
 * Garde la formation quand le groupe change de map.
 */
UCLASS()
class PROJECTIKKI_API AIkkiPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	const FIkkiFormationMembership& GetFormation() const { return Formation; }

	/** Serveur seulement ; les règles sont dans IkkiFormations. */
	void SetFormation(const FIkkiFormationMembership& NewFormation);

protected:
	/** Voyage en groupe : Unreal crée un nouvel état pour chaque joueur et y recopie l'ancien. */
	virtual void CopyProperties(APlayerState* PlayerState) override;

private:
	UPROPERTY(Replicated)
	FIkkiFormationMembership Formation;
};
