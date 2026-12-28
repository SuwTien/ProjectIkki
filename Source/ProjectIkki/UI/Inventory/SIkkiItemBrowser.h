#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SBox;
class SIkkiStatBars;
class UGameInstance;
class UIkkiItemCatalog;
struct FIkkiItemDefinition;

/** Une ligne de la liste : un objet à vendre ou à fabriquer, ou un exemplaire du hangar. */
struct FIkkiBrowserEntry
{
	FName ItemId;
	/** Nom affiché (« Chasseur n°2 » pour un exemplaire du hangar). */
	FString Name;
};

/**
 * Présentation commune des boutiques, de l'atelier et du hangar. À gauche, un filtre par classe d'avion (un hybride sort pour
 * chacune des siennes, un matériau toujours) et la liste sur une colonne ; au milieu, l'objet choisi en grand et ce que la page
 * met dessous ; à droite, ses stats comparées à ce qu'on a (IkkiStatComparison). Une ligne se désigne par sa place dans Entries.
 */
class PROJECTIKKI_API SIkkiItemBrowser : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiItemBrowser) : _GameInstance(nullptr), _PreviewOnHover(false) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
		SLATE_ARGUMENT(TArray<FIkkiBrowserEntry>, Entries)
		/** Bas d'une ligne de la liste (prix, « En service »...), relu à chaque image. */
		SLATE_ARGUMENT(TFunction<FText(int32)>, Bottom)
		/** Ligne éteinte : pas encore possible, ou ne va pas à l'avion. Reste cliquable. */
		SLATE_ARGUMENT(TFunction<bool(int32)>, IsDimmed)
		/** Ligne d'un objet déjà à nous et qui ne s'achète qu'une fois : bien grisée, son bas en vert. */
		SLATE_ARGUMENT(TFunction<bool(int32)>, IsOwned)
		/** Ce qui va sous l'image de l'objet montré (prix et Acheter, pièces montées...). */
		SLATE_ARGUMENT(TFunction<TSharedRef<SWidget>(int32)>, MakeFooter)
		/** Clic sur une ligne, avant qu'elle soit montrée. */
		SLATE_ARGUMENT(TFunction<void(int32)>, OnClicked)
		/** Montre l'objet sous la souris, puis revient à celui qu'on a choisi : comparer sans cliquer. */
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
	TSharedRef<SWidget> MakeDetail(int32 Index, const FIkkiItemDefinition& Item);

	bool PassesFilter(int32 Index) const;
	/** Change le filtre ; si l'objet choisi n'est plus dans la liste, montre le premier qui y est. */
	void SetFilter(FString Classes);
	void Click(int32 Index);
	/** Remplit le milieu et la droite. */
	void Show(int32 Index);
	const FIkkiItemDefinition* FindItem(int32 Index) const;

	TWeakObjectPtr<UIkkiItemCatalog> Catalog;
	TArray<FIkkiBrowserEntry> Entries;
	TWeakObjectPtr<UGameInstance> GameInstance;
	TFunction<FText(int32)> Bottom;
	TFunction<bool(int32)> IsDimmed;
	TFunction<bool(int32)> IsOwned;
	TFunction<TSharedRef<SWidget>(int32)> MakeFooter;
	TFunction<void(int32)> OnClicked;
	TSharedPtr<SBox> DetailBox;
	TSharedPtr<SIkkiStatBars> StatBars;
	FString Filter = TEXT("*");
	int32 SelectedIndex = INDEX_NONE;
};
