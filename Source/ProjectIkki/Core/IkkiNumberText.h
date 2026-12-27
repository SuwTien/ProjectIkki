#pragma once

#include "CoreMinimal.h"

/** Seul endroit qui dit comment un nombre à virgule s'écrit à l'écran : « 1,3 », « 12 » (un chiffre après la virgule au plus). */
namespace IkkiNumberText
{
	inline FString Make(float Value)
	{
		return FString::SanitizeFloat(FMath::RoundToDouble(Value * 10.0) / 10.0, 0).Replace(TEXT("."), TEXT(","));
	}

	/** Avec son signe : « +5 », « -15 ». */
	inline FString MakeSigned(float Value)
	{
		return (Value > 0.f ? TEXT("+") : TEXT("")) + Make(Value);
	}
}
