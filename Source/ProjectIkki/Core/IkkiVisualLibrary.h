#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "IkkiVisualLibrary.generated.h"

class UStaticMesh;
class UMeshComponent;
class USceneComponent;
class UStaticMeshComponent;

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

	/** Donne une couleur unie à un matériau d'un mesh (0 par défaut ; matériau de base du moteur). */
	static void ApplyColor(UMeshComponent* Mesh, const FLinearColor& Color, int32 ElementIndex = 0);

	/**
	 * À appeler dans un constructeur : crée un bloc (cube de base, 100 cm de côté) attaché à Parent.
	 * Sert aux silhouettes provisoires en blocs (avion, cibles d'entraînement).
	 */
	static UStaticMeshComponent* CreateBlock(UObject* Owner, USceneComponent* Parent, const TCHAR* Name,
		const FVector& Location, const FVector& Scale, bool bBlocksCollision);

	/** Silhouette provisoire de l'avion en blocs (axe X = avant), sans collision. Avion du joueur et hangar. À appeler dans un constructeur. */
	static void CreatePlaceholderShip(UObject* Owner, USceneComponent* Parent, TArray<TObjectPtr<UStaticMeshComponent>>& OutBlocks);

	/**
	 * Anneau de blocs dans le plan YZ (son axe est l'avant de Parent), sans collision : anneaux de course, portails.
	 * Thickness = épaisseur des blocs, en cm. À appeler dans un constructeur.
	 */
	static void CreateRing(UObject* Owner, USceneComponent* Parent, float Radius, float Thickness, int32 SegmentCount,
		TArray<TObjectPtr<UStaticMeshComponent>>& OutSegments);

	/** Couleur de la silhouette provisoire. */
	static FLinearColor GetShipColor() { return FLinearColor(0.75f, 0.12f, 0.08f); }
};
