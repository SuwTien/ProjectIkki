#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "IkkiAircraftPawn.generated.h"

class UCameraComponent;
class USphereComponent;
class USpringArmComponent;
class UStaticMeshComponent;
class UIkkiFlightComponent;

/**
 * Avion du joueur. Il ne fait qu'assembler ses composants :
 * collision, visuel provisoire (des blocs), caméra qui suit, et vol.
 */
UCLASS()
class PROJECTIKKI_API AIkkiAircraftPawn : public APawn
{
	GENERATED_BODY()

public:
	AIkkiAircraftPawn();

	UIkkiFlightComponent* GetFlight() const { return Flight; }

protected:
	virtual void BeginPlay() override;

private:
	UStaticMeshComponent* CreateBlock(const TCHAR* Name, const FVector& Location, const FVector& Scale);

	/** Altitude minimale au départ, en cm. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float MinStartAltitude = 5000.f;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<USphereComponent> Collision;

	/** Racine du visuel : c'est elle qui s'incline dans les virages. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<USceneComponent> VisualRoot;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TArray<TObjectPtr<UStaticMeshComponent>> Blocks;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<USpringArmComponent> CameraArm;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiFlightComponent> Flight;
};
