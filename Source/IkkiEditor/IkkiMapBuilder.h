#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "IkkiMapBuilder.generated.h"

class ALandscape;
class UMaterialInterface;

/** Fabrique la première version d'un niveau, pour les scripts d'Outils/Maps. Ensuite, le niveau se modifie à la main. */
UCLASS()
class IKKIEDITOR_API UIkkiMapBuilder : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Crée un paysage modifiable, centré sur l'origine, à partir d'un relief carré 16 bits (petit-boutiste, sans en-tête).
	 * Count = points par côté (126 x N + 1, par exemple 1009) ; Side = côté en cm ; ScaleZ = échelle Z du paysage.
	 */
	UFUNCTION(BlueprintCallable, Category = "Ikki")
	static ALandscape* CreateLandscape(UObject* WorldContext, const FString& HeightFile, int32 Count, float Side, float ScaleZ, UMaterialInterface* Material);
};
