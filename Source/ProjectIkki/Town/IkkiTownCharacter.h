#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "IkkiTownCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UStaticMeshComponent;
class UIkkiInteractComponent;
class UIkkiLookComponent;
class UIkkiWalkComponent;
class UIkkiWalkCycleComponent;
class UIkkiNameTagComponent;

/**
 * Petit personnage du joueur en ville. Il ne fait qu'assembler : modèle 3D choisi (UIkkiLookComponent), ou silhouette
 * en formes simples si le modèle n'est pas installé,
 * caméra derrière lui, marche (UIkkiWalkComponent), boutique visée (UIkkiInteractComponent) et balancement des membres.
 */
UCLASS()
class PROJECTIKKI_API AIkkiTownCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AIkkiTownCharacter();

	/** Demi-hauteur du personnage, en cm. */
	static constexpr float HalfHeight = 90.f;

	UIkkiLookComponent* GetLook() const { return Look; }

protected:
	virtual void BeginPlay() override;

private:
	/** Silhouette de secours, en formes simples. */
	void CreateBody();
	/** Affiche l'apparence choisie, ou la silhouette si son modèle manque. */
	void ShowLook();
	/** Met le modèle 3D et ses animations. Faux s'ils ne sont pas installés sur cette machine. */
	bool ApplyModel();
	void PaintBody();
	/** Un bras ou une jambe, accroché par le haut pour se balancer. */
	void CreateLimb(const TCHAR* PivotName, const TCHAR* BlockName, const FVector& PivotLocation, float Width, float Length,
		TArray<TObjectPtr<UStaticMeshComponent>>& OutBlocks);

	/** Porte la silhouette de secours, cachée quand il y a un modèle. Axe X = avant. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<USceneComponent> ShapeRoot;

	/** Vêtements (couleur vive), peau, et parties sombres (jambes, visière). */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TArray<TObjectPtr<UStaticMeshComponent>> ClothBlocks;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TArray<TObjectPtr<UStaticMeshComponent>> SkinBlocks;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TArray<TObjectPtr<UStaticMeshComponent>> DarkBlocks;

	/** Points d'attache des membres : jambe gauche, jambe droite, bras gauche, bras droit. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TArray<TObjectPtr<USceneComponent>> LimbPivots;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<USpringArmComponent> CameraArm;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiWalkComponent> Walk;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiWalkCycleComponent> WalkCycle;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiLookComponent> Look;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiInteractComponent> Interact;

	/** Nom affiché au-dessus. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiNameTagComponent> NameTag;
};
