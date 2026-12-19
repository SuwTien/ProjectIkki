#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "IkkiVisualLibrary.generated.h"

class UStaticMesh;
class UMeshComponent;

/**
 * Outils visuels partagés (formes de base du moteur, couleurs unies).
 * Utilisé par l'avion provisoire et le terrain d'essai : ne pas dupliquer ailleurs.
 */
UCLASS()
class PROJECTIKKI_API UIkkiVisualLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Forme de base du moteur : "Cube", "Plane", "Sphere", "Cylinder", "Cone". */
	static UStaticMesh* GetBasicShape(const TCHAR* ShapeName);

	/** Donne une couleur unie au matériau 0 d'un mesh (matériau de base du moteur). */
	static void ApplyColor(UMeshComponent* Mesh, const FLinearColor& Color);
};
