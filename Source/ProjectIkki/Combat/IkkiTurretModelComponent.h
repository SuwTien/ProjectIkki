#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "IkkiTurretModelComponent.generated.h"

class UIkkiTurretComponent;

/**
 * Tourelle visible sur l'avion, en formes simples pour l'instant : cachée hors du mode tourelle,
 * elle tourne avec le canon sur toutes les machines. Visuel seulement, sans collision.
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
