#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SBox;
class SIkkiShipCompareView;
class UGameInstance;
class UIkkiItemCatalog;
struct FIkkiItemDefinition;

/** Une ligne de la liste : un vaisseau à vendre, ou un exemplaire du hangar. */
struct FIkkiShipEntry
{
	FName ShipId;
	/** Nom affiché (« Chasseur n°2 » pour un exemplaire du hangar). */
	FString Name;
	/** Éteinte : pas encore le niveau. Reste cliquable. */
	bool bDimmed = false;
};

/**
 * Présentation commune de la boutique de vaisseaux et du hangar. À gauche, un filtre par classe (les hybrides sortent pour
 * chacune des leurs) et la liste sur une colonne ; au milieu, le vaisseau choisi en grand et ce que la page met dessous ;
 * à droite, ses stats comparées à celles de l'avion piloté. Une ligne se désigne par sa place dans Ships.
 */
class PROJECTIKKI_API SIkkiShipBrowser : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiShipBrowser) : _GameInstance(nullptr), _PreviewOnHover(false) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
		SLATE_ARGUMENT(TArray<FIkkiShipEntry>, Ships)
		/** Bas d'une ligne de la liste (prix, « En service »...), relu à chaque image. */
		SLATE_ARGUMENT(TFunction<FText(int32)>, Bottom)
		/** Ce qui va sous l'image du vaisseau montré (prix et Acheter, pièces montées...). */
		SLATE_ARGUMENT(TFunction<TSharedRef<SWidget>(int32)>, MakeFooter)
		/** Clic sur une ligne, avant qu'elle soit montrée. */
		SLATE_ARGUMENT(TFunction<void(int32)>, OnClicked)
		/** Montre le vaisseau sous la souris, puis revient à celui qu'on a choisi : comparer sans cliquer. */
		SLATE_ARGUMENT(bool, PreviewOnHover)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Choisit une ligne sans passer par OnClicked. */
	void Select(int32 Index);

private:
	TSharedRef<SWidget> MakeFilters();
	/** Classes : une lettre, ou « * » pour tout montrer. */
	TSharedRef<SWidget> MakeFilterButton(const FString& Label, const FString& Classes, float Width);
	TSharedRef<SWidget> MakeList(bool bPreviewOnHover);
	TSharedRef<SWidget> MakeDetail(int32 Index, const FIkkiItemDefinition& Ship);

	bool PassesFilter(int32 Index) const;
	/** Change le filtre ; si le vaisseau choisi n'est plus dans la liste, montre le premier qui y est. */
	void SetFilter(FString Classes);
	void Click(int32 Index);
	/** Remplit le milieu et la droite. */
	void Show(int32 Index);
	const FIkkiItemDefinition* FindShip(int32 Index) const;

	TWeakObjectPtr<UIkkiItemCatalog> Catalog;
	TArray<FIkkiShipEntry> Ships;
	TFunction<FText(int32)> Bottom;
	TFunction<TSharedRef<SWidget>(int32)> MakeFooter;
	TFunction<void(int32)> OnClicked;
	TSharedPtr<SBox> DetailBox;
	TSharedPtr<SIkkiShipCompareView> CompareView;
	FString Filter = TEXT("*");
	int32 SelectedIndex = INDEX_NONE;
};
