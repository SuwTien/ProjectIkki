#pragma once

#include "CoreMinimal.h"
#include "UI/Kit/IkkiInfoCard.h"

class UGameInstance;
struct FIkkiBonusTotals;

/** Fiche d'un vaisseau (Data/Fiches.csv) en lignes de texte, pour la fiche au survol (IkkiItemInfo). En grand, c'est IkkiStatComparison. */
namespace IkkiShipSheetInfo
{
	/** En-tête comprise : pour chaque stat, sa valeur sans aucun point et son coefficient ; puis le vol, le Flux et les soins. Bonuses = ceux de l'exemplaire, écrits à côté. */
	TArray<FIkkiInfoLine> MakeLines(const UGameInstance* GameInstance, FName ShipId, const FIkkiBonusTotals& Bonuses);
}
