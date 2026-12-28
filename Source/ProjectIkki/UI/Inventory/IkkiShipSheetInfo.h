#pragma once

#include "CoreMinimal.h"
#include "UI/Kit/IkkiInfoCard.h"

class UGameInstance;

/** Fiche d'un vaisseau (Data/Fiches.csv) en lignes de texte, pour la fiche au survol (IkkiItemInfo). En grand, c'est SIkkiShipCompareView. */
namespace IkkiShipSheetInfo
{
	/** En-tête comprise : pour chaque stat, sa valeur sans aucun point et son coefficient ; puis le vol, le Flux et les soins. */
	TArray<FIkkiInfoLine> MakeLines(const UGameInstance* GameInstance, FName ShipId);
}
