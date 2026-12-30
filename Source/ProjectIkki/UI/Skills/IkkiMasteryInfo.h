#pragma once

#include "CoreMinimal.h"

class UGameInstance;
struct FIkkiInfoCard;

/** Remplit la fiche au survol d'une maîtrise : ce qu'elle apporte au niveau du pilote, puis au niveau maximum. */
namespace IkkiMasteryInfo
{
	/** Non remplie si la maîtrise n'existe pas. */
	TOptional<FIkkiInfoCard> Make(const UGameInstance& GameInstance, FName MasteryId);
}
