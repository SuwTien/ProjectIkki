#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemInstance.h"
#include "UI/Kit/SIkkiStatBars.h"
#include "Widgets/SCompoundWidget.h"

class SBox;
class SScrollBox;
class UGameInstance;
struct FIkkiItemDefinition;
struct FIkkiSkillDefinition;

/** Une ligne de la liste : un objet à vendre ou à fabriquer, un exemplaire du hangar, ou un rang de compétence. */
struct FIkkiBrowserEntry
{
	/** None = ligne ignorée (objet retiré des tableaux). */
	FName Id;
	/** Nom affiché (« Chasseur n°2 » pour un exemplaire du hangar). */
	FString Name;
	/** « Lv10 », ou vide. */
	FString Level;
	/** Classes qui la font sortir avec leur filtre : des lettres, ou « * » pour toujours. */
	FString Classes = TEXT("*");
	/** Sous le nom, les avions concernés, ou vide. */
	FString Subtitle;
	FString Description;
	FName Icon;
	FString Letters;
	FLinearColor Color = FLinearColor::White;
	/** Teinte d'une photo d'avion. */
	FLinearColor Tint = FLinearColor::White;

	/** Bonus de l'exemplaire montré, pour sa fiche au survol (enchanteur). */
	FIkkiItemBonuses Bonuses;

	PROJECTIKKI_API static FIkkiBrowserEntry FromItem(const FIkkiItemDefinition& Item, const FString& Name);
	PROJECTIKKI_API static FIkkiBrowserEntry FromSkill(const FIkkiSkillDefinition& Skill);
};

/**
 * Présentation commune des boutiques, de l'atelier et du hangar. À gauche, un filtre par classe d'avion (un hybride sort pour
 * chacune des siennes, un matériau toujours ; voir CommonApart) et la liste sur une colonne ; au milieu, l'objet choisi en grand et ce que la page
 * met dessous ; à droite, ses stats comparées à ce qu'on a. Une ligne se désigne par sa place dans Entries.
 */
class PROJECTIKKI_API SIkkiItemBrowser : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiItemBrowser) : _GameInstance(nullptr), _PreviewOnHover(false), _SmallPortrait(false), _CommonApart(false) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
		SLATE_ARGUMENT(TArray<FIkkiBrowserEntry>, Entries)
		/** Stats d'une ligne ; par défaut, celles d'un objet (IkkiStatComparison). */
		SLATE_ARGUMENT(TFunction<FIkkiStatBarSheet(int32)>, MakeStats)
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
		/** Image plus petite, pour une page qui a beaucoup à mettre dessous. */
		SLATE_ARGUMENT(bool, SmallPortrait)
		/** Ce qui va à tous les avions ne sort que sous « Tous », et « Tous » ne montre que cela (compétences). */
		SLATE_ARGUMENT(bool, CommonApart)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Choisit une ligne sans passer par OnClicked. */
	void Select(int32 Index);

	/** Choisit la première ligne qui passe le filtre ; si aucune, vide le milieu et la droite. */
	void SelectFirst();

	/** Remplace les lignes (après un achat) : garde le filtre et la ligne choisie, ou montre la première s'il n'y en a plus. */
	void SetEntries(const TArray<FIkkiBrowserEntry>& InEntries);

private:
	TSharedRef<SWidget> MakeFilters();
	/** Classes : une lettre, ou « * » pour tout montrer. */
	TSharedRef<SWidget> MakeFilterButton(const FString& Label, const FString& Classes, float Width);
	void FillList();
	TSharedRef<SWidget> MakeDetail(int32 Index);

	bool PassesFilter(int32 Index) const;
	/** Change le filtre ; si l'objet choisi n'est plus dans la liste, montre le premier qui y est. */
	void SetFilter(FString Classes);
	void Click(int32 Index);
	/** Remplit le milieu et la droite. */
	void Show(int32 Index);

	TArray<FIkkiBrowserEntry> Entries;
	TWeakObjectPtr<UGameInstance> GameInstance;
	TFunction<FIkkiStatBarSheet(int32)> MakeStats;
	TFunction<FText(int32)> Bottom;
	TFunction<bool(int32)> IsDimmed;
	TFunction<bool(int32)> IsOwned;
	TFunction<TSharedRef<SWidget>(int32)> MakeFooter;
	TFunction<void(int32)> OnClicked;
	TSharedPtr<SScrollBox> ListBox;
	TSharedPtr<SBox> DetailBox;
	TSharedPtr<SIkkiStatBars> StatBars;
	FString Filter = TEXT("*");
	int32 SelectedIndex = INDEX_NONE;
	bool bPreviewOnHover = false;
	bool bSmallPortrait = false;
	bool bCommonApart = false;
};
