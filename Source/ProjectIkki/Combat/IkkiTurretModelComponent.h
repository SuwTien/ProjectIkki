#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "IkkiTurretModelComponent.generated.h"

class UIkkiTurretComponent;

/**
 * Canon de la tourelle visible sur l'avion, une forme simple pour l'instant : caché hors du mode tourelle,
 * il tourne sur toutes les machines. Visuel seulement, sans collision.
 */
UCLASS(ClassGroup = (Ikki))
class PROJECTIKKI_API UIkkiTurretModelComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UIkkiTurretModelComponent();

	/** À appeler dans le constructeur de l'avion, une fois attaché : pose la tourelle et ses pièces. */
	void CreateParts(UObject* InOwner, const UIkkiTurretComponent& InTurret);

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	TWeakObjectPtr<UIkkiTurretComponent> Turret;
};
