#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "IkkiInventoryScreen.generated.h"

class APlayerController;
class SWidget;

/** Ouvre et ferme la fenêtre d'inventaire en jeu (touche I) : souris libre, l'avion va tout droit. */
UCLASS()
class PROJECTIKKI_API UIkkiInventoryScreen : public UObject
{
	GENERATED_BODY()

public:
	void Toggle(APlayerController* Controller);
	void Close();
	bool IsOpen() const { return Window.IsValid(); }

private:
	void Open(APlayerController* Controller);

	TWeakObjectPtr<APlayerController> Owner;
	TSharedPtr<SWidget> Window;
};
