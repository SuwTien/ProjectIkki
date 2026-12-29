#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Inventory/IkkiLootCatalog.h"
#include "IkkiLootCrate.generated.h"

class UStaticMeshComponent;

/**
 * Caisse de butin lâchée par un mob abattu : elle flotte en tournant, le premier avion
 * qui passe dedans la ramasse (crédits et objets), et elle disparaît au bout d'un moment.
 * Créée par le serveur, recopiée à tous ; c'est lui qui décide qui la ramasse.
 */
UCLASS()
class PROJECTIKKI_API AIkkiLootCrate : public AActor
{
	GENERATED_BODY()

public:
	AIkkiLootCrate();

	/** Serveur : tire le butin de cette source (Data/Butin.csv) et pose une caisse, sauf si elle serait vide. */
	static void Drop(UWorld* World, const FVector& Location, FName Source);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	/** L'avion qui ramasse, ou nullptr. */
	APawn* FindPicker() const;

	/** L'avion le plus proche à moins de Radius (cm) qui a le droit de prendre la caisse, ou nullptr. */
	APawn* FindNearestPlane(float Radius) const;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UStaticMeshComponent> Box;

	/** Contenu, connu seulement de la machine qui décide (le serveur). */
	FIkkiLoot Loot;
};
