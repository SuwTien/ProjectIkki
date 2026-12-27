#include "UI/Skills/SIkkiSkillRow.h"

#include "Core/IkkiLevelText.h"
#include "Engine/GameInstance.h"
#include "Skills/IkkiSkillCatalog.h"
#include "Skills/IkkiSkillOwnership.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiButton.h"
#include "UI/Skills/SIkkiSkillSlot.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float SkillRowTextWidth = 420.f;
	constexpr float SkillRowBuyWidth = 140.f;
}

void SIkkiSkillRow::Construct(const FArguments& InArgs)
{
	GameInstance = InArgs._GameInstance;
	Classes = InArgs._Classes;
	SkillId = InArgs._SkillId;

	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SIkkiSkillSlot).GameInstance(InArgs._GameInstance).Classes(Classes).SkillId(SkillId)
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(IkkiUiStyle::Spacing, 0.f)
		[
			SNew(SBox)
			.WidthOverride(SkillRowTextWidth)
			[
				SNew(STextBlock)
				.Font(IkkiUiStyle::BodyFont())
				.ColorAndOpacity(IkkiUiStyle::Text())
				.Text_Lambda([this]() { return FText::FromString(DescribeRank()); })
			]
		];
	if (InArgs._AtHangar)
	{
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SIkkiButton)
			.Text(FText::FromString(TEXT("Acheter")))
			.Width(SkillRowBuyWidth)
			.OnClicked(FSimpleDelegate::CreateSP(this, &SIkkiSkillRow::Buy))
		];
	}
	ChildSlot[ Row ];
}

FString SIkkiSkillRow::DescribeRank() const
{
	const UIkkiSkillCatalog* Catalog = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiSkillCatalog>() : nullptr;
	const UIkkiSkillOwnership* Owned = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiSkillOwnership>() : nullptr;
	const FIkkiSkillDefinition* First = Catalog ? Catalog->Find(SkillId) : nullptr;
	if (!First || !Owned)
	{
		return FString();
	}
	const int32 Rank = Owned->GetOwnedRank(Classes, SkillId);
	const FIkkiSkillDefinition* Next = Catalog->FindNextRank(SkillId, Rank);
	const FString Have = Rank > 0 ? FString::Printf(TEXT("%s - %s"), *First->Name, *IkkiLevelText::Make(Rank)) : FString::Printf(TEXT("%s - pas achet\u00E9e"), *First->Name);
	const FString Then = Next
		? FString::Printf(TEXT("%s : %d cr\u00E9dits, pilote %s"), *IkkiLevelText::Make(Next->Rank), Next->Price, *IkkiLevelText::Make(Next->Level))
		: FString(TEXT("Niveau maximum"));
	return Feedback.IsEmpty() ? Have + TEXT("\n") + Then : Have + TEXT("\n") + Then + TEXT(" - ") + Feedback;
}

void SIkkiSkillRow::Buy()
{
	Feedback.Reset();
	UIkkiSkillOwnership* Owned = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiSkillOwnership>() : nullptr;
	if (!Owned)
	{
		return;
	}
	switch (Owned->BuyNext(Classes, SkillId))
	{
	case UIkkiSkillOwnership::EBuyResult::LevelTooLow: Feedback = TEXT("niveau trop bas"); break;
	case UIkkiSkillOwnership::EBuyResult::NotEnoughCredits: Feedback = TEXT("pas assez de cr\u00E9dits"); break;
	default: break;
	}
}
