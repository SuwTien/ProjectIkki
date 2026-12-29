#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "IkkiTreeCollision.generated.h"

class UFoliageType_InstancedStaticMesh;

/** Collision des arbres peints : le tronc arrête les avions, le feuillage se traverse. Pour les scripts d'Outils/Maps. */
UCLASS()
class IKKIEDITOR_API UIkkiTreeCollision : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Donne au modèle de l'arbre des capsules qui suivent le tronc (Points du pied au sommet et Radius, en cm, repère du modèle),
	 * puis règle l'espèce et tous ses arbres déjà plantés. Sans Points : l'arbre se traverse de nouveau.
	 * Renvoie le nombre d'arbres réglés. Ne sauvegarde rien.
	 */
	UFUNCTION(BlueprintCallable, Category = "Ikki")
	static int32 SetTrunk(UObject* WorldContext, UFoliageType_InstancedStaticMesh* Tree, const TArray<FVector>& Points, float Radius);
};
