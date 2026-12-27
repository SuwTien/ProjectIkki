#pragma once

#include "CoreMinimal.h"

/** Seul endroit qui dit comment un niveau s'écrit à l'écran (avion, objet, compétence, mob) : « Lv1 », lisible dans toutes les langues. */
namespace IkkiLevelText
{
	inline FString Make(int32 Level)
	{
		return FString::Printf(TEXT("Lv%d"), Level);
	}
}
