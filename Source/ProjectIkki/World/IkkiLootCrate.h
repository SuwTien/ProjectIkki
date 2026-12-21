#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Inventory/IkkiLootCatalog.h"
#include "IkkiLootCrate.generated.h"

class UStaticMeshComponent;

/**
 * Caisse de butin lâchée par un mob ou une cible abattue : elle flotte en tournant, le premier avion
 * qui passe dedans la ramasse (crédits et objets), et elle disparaît au bout d'un moment.
 * Caisse partagée (mob) : créée par le serveur, recopiée à tous, c'est lui qui décide qui la ramasse.
 * Caisse locale (cible d'entraînement, propre à chaque joueur) : seulement pour l'avion de cette machine.
 */
UCLASS()
class PROJECTIKKI_API AIkkiLootCrate : public AActor
{
	GENERATED_BODY()

public:
	AIkkiLootCrate();

	/** Tire le butin de cette source (Data/Butin.csv) et pose une caisse, sauf si elle serait vide. */
	static void Drop(UWorld* World, const FVector& Location, FName Source, bool bShared);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	/** L'avion qui ramasse, ou nullptr. */
	APawn* FindPicker() const;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UStaticMeshComponent> Box;

	/** Contenu, connu seulement de la machine qui décide (le serveur pour une caisse partagée). */
	FIkkiLoot Loot;
	bool bShared = true;
};
