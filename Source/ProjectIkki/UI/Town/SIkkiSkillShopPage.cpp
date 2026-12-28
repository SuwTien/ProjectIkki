#include "UI/Town/SIkkiSkillShopPage.h"

#include "Core/IkkiLevelText.h"
#include "Data/IkkiTownShop.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Skills/IkkiSkillCatalog.h"
#include "Skills/IkkiSkillOwnership.h"
#include "UI/Inventory/SIkkiItemBrowser.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Skills/IkkiSkillComparison.h"
#include "UI/Town/IkkiShopWidgets.h"
#include "UI/Town/SIkkiShopFrame.h"
#include "Widgets/SBoxPanel.h"

void SIkkiSkillShopPage::Construct(const FArguments& InArgs)
{
	GameInstance = InArgs._GameInstance;
	if (!InArgs._Shop || !InArgs._GameInstance)
	{
		return;
	}

	const TArray<FIkkiBrowserEntry> Entries = ReadEntries();
	ChildSlot
	[
		SNew(SIkkiShopFrame)
		.Shop(InArgs._Shop)
		.Inventory(InArgs._GameInstance->GetSubsystem<UIkkiInventory>())
		.Centered(true)
		.Status_Lambda([this]() { return FText::FromString(LastResult); })
		.OnClose(InArgs._OnClose)
		[
			SAssignNew(Browser, SIkkiItemBrowser)
			.GameInstance(InArgs._GameInstance)
			.Entries(Entries)
			.MakeStats([this](int32 Index)
			{
				const FIkkiSkillDefinition* Next = FindNext(Index);
				return Next ? IkkiSkillComparison::Make(GameInstance.Get(), *Next, GetOwnedRank(Index)) : FIkkiStatBarSheet();
			})
			.Bottom([this](int32 Index) { return GetPriceText(Index); })
			.IsDimmed([this](int32 Index) { return IsDimmed(Index); })
			.MakeFooter([this](int32 Index) { return MakeFooter(Index); })
		]
	];
	// Ouvre sur la première compétence utile au pilote.
	int32 First = 0;
	while (First < SkillIds.Num() && IsDimmed(First))
	{
		++First;
	}
	Browser->Select(First < SkillIds.Num() ? First : 0);
}

TArray<FIkkiBrowserEntry> SIkkiSkillShopPage::ReadEntries()
{
	// Celles de tous les avions, même ceux qu'on n'a pas, dans l'ordre du tableau.
	FString AllClasses;
	for (const TCHAR Class : IkkiAircraftClass::All)
	{
		AllClasses.AppendChar(Class);
	}
	TArray<const FIkkiSkillDefinition*> Skills;
	const UIkkiSkillCatalog* Catalog = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiSkillCatalog>() : nullptr;
	if (Catalog)
	{
		Catalog->GetForClass(AllClasses, Skills);
	}

	TArray<FIkkiBrowserEntry> Entries;
	SkillIds.Reset();
	for (const FIkkiSkillDefinition* Skill : Skills)
	{
		const int32 Index = SkillIds.Add(Skill->Id);
		if (const FIkkiSkillDefinition* Next = FindNext(Index))
		{
			Entries.Add(FIkkiBrowserEntry::FromSkill(*Next));
		}
		else
		{
			SkillIds.RemoveAt(Index); // Rang maximum : plus rien à vendre.
		}
	}
	return Entries;
}

int32 SIkkiSkillShopPage::GetOwnedRank(int32 Index) const
{
	const UIkkiSkillOwnership* Owned = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiSkillOwnership>() : nullptr;
	return Owned && SkillIds.IsValidIndex(Index) ? Owned->GetOwnedRank(SkillIds[Index]) : 0;
}

const FIkkiSkillDefinition* SIkkiSkillShopPage::FindNext(int32 Index) const
{
	const UIkkiSkillCatalog* Catalog = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiSkillCatalog>() : nullptr;
	return Catalog && SkillIds.IsValidIndex(Index) ? Catalog->FindNextRank(SkillIds[Index], GetOwnedRank(Index)) : nullptr;
}

bool SIkkiSkillShopPage::IsForSale(int32 Index) const
{
	const UIkkiSkillOwnership* Owned = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiSkillOwnership>() : nullptr;
	if (!Owned || !SkillIds.IsValidIndex(Index))
	{
		return false;
	}
	const UIkkiSkillOwnership::EBuyResult Result = Owned->CanBuyNext(SkillIds[Index]);
	return Result == UIkkiSkillOwnership::EBuyResult::Bought || Result == UIkkiSkillOwnership::EBuyResult::NotEnoughCredits;
}

bool SIkkiSkillShopPage::IsDimmed(int32 Index) const
{
	const UIkkiInventory* Inventory = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiInventory>() : nullptr;
	const FIkkiSkillDefinition* Next = FindNext(Index);
	return !Inventory || !Next || !IsForSale(Index) || !Next->FitsClass(Inventory->GetAircraftClasses());
}

FText SIkkiSkillShopPage::GetPriceText(int32 Index) const
{
	const FIkkiSkillDefinition* Next = FindNext(Index);
	if (!Next)
	{
		return FText::GetEmpty();
	}
	if (Next->bSoon)
	{
		return FText::FromString(TEXT("Bient\u00F4t"));
	}
	return IsForSale(Index) ? IkkiShopWidgets::MakePrice(Next->Price) : IkkiShopWidgets::MakeRequiredLevel(Next->Level);
}

TSharedRef<SWidget> SIkkiSkillShopPage::MakeFooter(int32 Index)
{
	const int32 Rank = GetOwnedRank(Index);
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			IkkiShopWidgets::MakeLine(FText::FromString(TEXT("Ce que tu as")),
				FText::FromString(Rank > 0 ? IkkiLevelText::Make(Rank) : FString(TEXT("Pas achet\u00E9e"))))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, IkkiUiStyle::Spacing, 0.f, 0.f)
		[
			IkkiShopWidgets::MakeAction(
				TAttribute<FText>::CreateLambda([this, Index]() { return GetPriceText(Index); }),
				TEXT("Acheter"), FSimpleDelegate::CreateSP(this, &SIkkiSkillShopPage::BuyNext, Index),
				TAttribute<bool>::CreateLambda([this, Index]() { return IsForSale(Index); }))
		];
}

void SIkkiSkillShopPage::BuyNext(int32 Index)
{
	const FIkkiSkillDefinition* Next = FindNext(Index);
	if (!Next)
	{
		return;
	}
	switch (GameInstance->GetSubsystem<UIkkiSkillOwnership>()->BuyNext(Next->Id))
	{
	case UIkkiSkillOwnership::EBuyResult::Bought:
		LastResult = Next->Rank > 1 ? FString::Printf(TEXT("%s passe au %s !"), *Next->Name, *IkkiLevelText::Make(Next->Rank))
			: Next->Name + TEXT(" achet\u00E9e ! Pour la mettre sur la barre : touche K.");
		// La ligne passe au rang suivant, ou disparaît au rang maximum.
		Browser->SetEntries(ReadEntries());
		break;
	case UIkkiSkillOwnership::EBuyResult::NotEnoughCredits: LastResult = TEXT("Pas assez de cr\u00E9dits."); break;
	case UIkkiSkillOwnership::EBuyResult::LevelTooLow: LastResult = TEXT("Ton niveau de pilote est trop bas."); break;
	case UIkkiSkillOwnership::EBuyResult::NotReleased: LastResult = TEXT("Pas encore dans le jeu."); break;
	default: break;
	}
}
