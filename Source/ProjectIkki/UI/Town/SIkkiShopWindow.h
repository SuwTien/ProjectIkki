#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class APawn;
class SIkkiAircraftWindow;
class UGameInstance;
struct FIkkiTownShop;

/**
 * Fenêtre d'une boutique de la ville : choisit la page selon son genre (Data/Boutiques.csv) et réutilise la fenêtre de l'avion.
 * Un nouveau genre de boutique = une valeur de EIkkiShopKind, son mot dans IkkiShopCatalog.cpp, et un cas ici.
 */
class PROJECTIKKI_API SIkkiShopWindow : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiShopWindow) : _GameInstance(nullptr), _Pawn(nullptr), _Shop(nullptr) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
		SLATE_ARGUMENT(APawn*, Pawn)
		SLATE_ARGUMENT(const FIkkiTownShop*, Shop)
		SLATE_EVENT(FSimpleDelegate, OnClose)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Fenêtre de l'avion affichée ici (genre Hangar), sinon nul : ses touches I et K changent d'onglet. */
	TSharedPtr<SIkkiAircraftWindow> GetAircraftWindow() const { return AircraftWindow; }

private:
	TSharedRef<SWidget> MakePage(const FArguments& InArgs);

	TSharedPtr<SIkkiAircraftWindow> AircraftWindow;
};
