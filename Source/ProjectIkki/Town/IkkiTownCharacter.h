#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "IkkiTownCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UStaticMeshComponent;
class UIkkiWalkComponent;
class UIkkiWalkCycleComponent;

/**
 * Petit personnage du joueur en ville. Il ne fait qu'assembler : silhouette provisoire en formes simples,
 * caméra derrière lui, marche (UIkkiWalkComponent) et balancement des membres.
 */
UCLASS()
class PROJECTIKKI_API AIkkiTownCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AIkkiTownCharacter();

	/** Demi-hauteur du personnage, en cm. */
	static constexpr float HalfHeight = 90.f;

protected:
	virtual void BeginPlay() override;

private:
	void CreateBody();
	/** Un bras ou une jambe, accroché par le haut pour se balancer. */
	void CreateLimb(const TCHAR* PivotName, const TCHAR* BlockName, const FVector& PivotLocation, float Width, float Length,
		TArray<TObjectPtr<UStaticMeshComponent>>& OutBlocks);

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
};
