#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SIkkiItemBrowser;
class UGameInstance;
struct FIkkiBrowserEntry;
struct FIkkiSkillDefinition;
struct FIkkiTownShop;

/**
 * Boutique des compétences, dans un SIkkiItemBrowser comme les autres. Chaque compétence n'a qu'une ligne : le prochain rang
 * à acheter (UIkkiSkillOwnership). Les rangs déjà achetés n'y sont plus, ni les compétences au rang maximum.
 */
class PROJECTIKKI_API SIkkiSkillShopPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiSkillShopPage) : _Shop(nullptr), _GameInstance(nullptr) {}
		SLATE_ARGUMENT(const FIkkiTownShop*, Shop)
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
		SLATE_EVENT(FSimpleDelegate, OnClose)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	/** Relit ce qui reste à acheter dans SkillIds et rend les lignes, à la même place dans les deux listes. */
	TArray<FIkkiBrowserEntry> ReadEntries();
	/** Le prochain rang de la compétence de cette ligne, ou nullptr s'il n'y en a plus. */
	const FIkkiSkillDefinition* FindNext(int32 Index) const;
	int32 GetOwnedRank(int32 Index) const;
	/** Prix, niveau de pilote qui manque, ou « Bientôt ». */
	FText GetPriceText(int32 Index) const;
	/** Vrai si le pilote a le niveau et que la compétence marche en vol ; les crédits se vérifient au clic. */
	bool IsForSale(int32 Index) const;
	/** Pas en vente, ou ne sert pas dans l'avion piloté (elle s'achète quand même). */
	bool IsDimmed(int32 Index) const;
	TSharedRef<SWidget> MakeFooter(int32 Index);
	void BuyNext(int32 Index);

	TWeakObjectPtr<UGameInstance> GameInstance;
	TArray<FName> SkillIds;
	TSharedPtr<SIkkiItemBrowser> Browser;
	/** Résultat du dernier achat (« Pas assez de crédits »...). */
	FString LastResult;
};
