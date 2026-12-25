#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "IkkiGameWindow.generated.h"

class APlayerController;
class SWidget;

/**
 * Une fenêtre ouverte en jeu (avion : I, K ; boutiques de la ville) : souris libre, l'avion va tout droit,
 * les touches du jeu restent actives. Le contenu est donné à l'ouverture.
 */
UCLASS()
class PROJECTIKKI_API UIkkiGameWindow : public UObject
{
	GENERATED_BODY()

public:
	void Toggle(APlayerController* Controller, TFunctionRef<TSharedRef<SWidget>()> MakeContent);
	void Close();
	/** Libère la souris (l'avion va tout droit) ou la rend au jeu. Les touches du jeu restent actives. */
	static void FreeMouse(APlayerController* Controller, bool bFree);
	bool IsOpen() const { return Window.IsValid(); }

private:
	void Open(APlayerController* Controller, TFunctionRef<TSharedRef<SWidget>()> MakeContent);

	TWeakObjectPtr<APlayerController> Owner;
	TSharedPtr<SWidget> Window;
};
