#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiShipSheet.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiShipSheets.generated.h"

/**
 * Fiches des avions, lues dans Data/Fiches.csv (une ligne par vaisseau de Data/Objets/Vaisseaux.csv, même Id).
 * Seul endroit qui calcule une stat : avion + points du pilote x coefficient de l'avion. Tout s'additionne.
 */
UCLASS()
class PROJECTIKKI_API UIkkiShipSheets : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Fiche de ce vaisseau (valeurs par défaut s'il n'en a pas). */
	const FIkkiShipSheet& Get(FName ShipId) const;

	/** Ce que ces points du pilote rapportent dans cet avion. */
	float GetPointsBonus(FName ShipId, EIkkiStat Stat, int32 Points) const;

	/** Valeur totale : avion + points du pilote. */
	float GetStatValue(FName ShipId, EIkkiStat Stat, int32 Points) const;

private:
	TMap<FName, FIkkiShipSheet> Sheets;
	FIkkiShipSheet DefaultSheet;
};
