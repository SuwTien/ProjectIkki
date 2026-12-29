#include "UI/Skills/SIkkiSkillSlot.h"

#include "Core/IkkiLevelText.h"
#include "Core/IkkiNumberText.h"
#include "Engine/GameInstance.h"
#include "Skills/IkkiSkillBar.h"
#include "Skills/IkkiSkillOwnership.h"
#include "Skills/IkkiSkillCatalog.h"
#include "UI/Inventory/SIkkiItemSlot.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiIcon.h"
#include "UI/Kit/SIkkiInfoToolTip.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

TSharedRef<FIkkiSkillDragOp> FIkkiSkillDragOp::New(const FIkkiSkillDefinition& Skill, int32 InFromBarIndex)
{
	TSharedRef<FIkkiSkillDragOp> Operation = MakeShared<FIkkiSkillDragOp>();
	Operation->SkillId = Skill.Id;
	Operation->FromBarIndex = InFromBarIndex;
	Operation->Color = Skill.Color;
	Operation->ShortName = SIkkiItemSlot::MakeShortName(Skill.Name, Skill.Letters);
	Operation->IconName = Skill.Icon;
	Operation->Construct();
	return Operation;
}

TSharedPtr<SWidget> FIkkiSkillDragOp::GetDefaultDecorator() const
{
	return SIkkiItemSlot::MakeIcon(FSlateColor(Color), ShortName, IconName);
}

FText SIkkiSkillSlot::GetKeyText(int32 InBarIndex)
{
	return FText::AsNumber((InBarIndex + 1) % 10);
}

void SIkkiSkillSlot::Construct(const FArguments& InArgs)
{
	GameInstance = InArgs._GameInstance;
	Classes = InArgs._Classes;
	BarIndex = InArgs._BarIndex;
	FixedSkillId = InArgs._SkillId;

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(IkkiUiStyle::SolidBrush())
		.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.6f))
		.Padding(2.f)
		.ToolTip(SIkkiInfoToolTip::Make(FIkkiOnMakeInfo::CreateSP(this, &SIkkiSkillSlot::MakeInfo)))
		[
			// Niveau acheté en bas, touche de la barre en haut à gauche.
			SIkkiItemSlot::MakeIcon(TAttribute<FSlateColor>(this, &SIkkiSkillSlot::GetIconColor), TAttribute<FText>(this, &SIkkiSkillSlot::GetShortName),
				TAttribute<FName>::CreateLambda([this]() { const FIkkiSkillDefinition* Skill = GetSkill(); return Skill ? Skill->Icon : FName(); }),
				TAttribute<FText>(this, &SIkkiSkillSlot::GetLevelText),
				IsBarSlot() ? GetKeyText(BarIndex) : FText::GetEmpty())
		]
	];
}

const FIkkiSkillDefinition* SIkkiSkillSlot::GetSkill() const
{
	UGameInstance* Instance = GameInstance.Get();
	if (!Instance)
	{
		return nullptr;
	}
	const UIkkiSkillCatalog* Catalog = Instance->GetSubsystem<UIkkiSkillCatalog>();
	UIkkiSkillBar* Bar = Instance->GetSubsystem<UIkkiSkillBar>();
	const FName Id = IsBarSlot() ? (Bar ? Bar->GetSlot(Classes, BarIndex) : NAME_None) : FixedSkillId;
	// La compétence au rang acheté ; pas achetée : son premier rang, montré grisé.
	return Catalog && !Id.IsNone() ? Catalog->FindRank(Id, FMath::Max(1, GetOwnedRank())) : nullptr;
}

int32 SIkkiSkillSlot::GetOwnedRank() const
{
	const UIkkiSkillOwnership* Owned = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiSkillOwnership>() : nullptr;
	UIkkiSkillBar* Bar = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiSkillBar>() : nullptr;
	const FName Id = IsBarSlot() ? (Bar ? Bar->GetSlot(Classes, BarIndex) : NAME_None) : FixedSkillId;
	return Owned && !Id.IsNone() ? Owned->GetOwnedRank(Id) : 0;
}

FSlateColor SIkkiSkillSlot::GetIconColor() const
{
	const FIkkiSkillDefinition* Skill = GetSkill();
	if (!Skill)
	{
		return FSlateColor(FLinearColor(1.f, 1.f, 1.f, 0.06f));
	}
	// Pas achetée : grisée.
	return FSlateColor(GetOwnedRank() > 0 ? Skill->Color : FLinearColor(0.25f, 0.25f, 0.25f, 0.6f));
}

FText SIkkiSkillSlot::GetShortName() const
{
	const FIkkiSkillDefinition* Skill = GetSkill();
	return Skill ? SIkkiItemSlot::MakeShortName(Skill->Name, Skill->Letters) : FText::GetEmpty();
}

FText SIkkiSkillSlot::GetLevelText() const
{
	const int32 Rank = GetSkill() ? GetOwnedRank() : 0;
	return Rank > 0 ? FText::FromString(IkkiLevelText::Make(Rank)) : FText::GetEmpty();
}

TOptional<FIkkiInfoCard> SIkkiSkillSlot::MakeInfo() const
{
	const FIkkiSkillDefinition* Skill = GetSkill();
	if (!Skill)
	{
		return TOptional<FIkkiInfoCard>();
	}
	FIkkiInfoCard Info;
	Info.Key = Skill->Id.ToString() + FString::FromInt(Skill->Rank);
	Info.Title = Skill->Name;
	Info.Subtitle = FString::Printf(TEXT("Comp\u00E9tence %s\nPour : %s"), *IkkiLevelText::Make(Skill->Rank), *IkkiAircraftClass::DescribeClasses(Skill->AircraftClasses));
	Info.IconName = Skill->Icon;
	Info.IconColor = Skill->Color;
	Info.IconLetters = GetShortName();
	Info.Lines.Add({ TEXT("Flux"), IkkiNumberText::Make(Skill->FluxCost) + (Skill->IsToggle() ? TEXT(" /s") : TEXT("")) });
	if (Skill->IsToggle())
	{
		Info.Lines.Add({ TEXT("Touche"), TEXT("active / d\u00E9sactive") });
	}
	else
	{
		Info.Lines.Add({ TEXT("Recharge"), IkkiNumberText::Make(Skill->Cooldown) + TEXT(" s") });
	}
	Info.Description = Skill->Description;
	Info.Notes.Add({ UIkkiSkillCatalog::GetEffectText(*Skill), IkkiUiStyle::Gain() });
	Info.Notes.Add({ IsBarSlot() ? TEXT("Clic droit : retirer de la barre") : TEXT("Glisser sur la barre (touches 1 \u00E0 0)") });
	return Info;
}

FReply SIkkiSkillSlot::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	// Seule une compétence achetée se glisse sur la barre.
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && GetSkill() && GetOwnedRank() > 0)
	{
		return FReply::Handled().DetectDrag(SharedThis(this), EKeys::LeftMouseButton);
	}
	UIkkiSkillBar* Bar = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiSkillBar>() : nullptr;
	if (MouseEvent.GetEffectingButton() == EKeys::RightMouseButton && IsBarSlot() && Bar)
	{
		Bar->SetSlot(Classes, BarIndex, NAME_None);
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

FReply SIkkiSkillSlot::OnDragDetected(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	const FIkkiSkillDefinition* Skill = GetSkill();
	return Skill ? FReply::Handled().BeginDragDrop(FIkkiSkillDragOp::New(*Skill, BarIndex)) : FReply::Unhandled();
}

FReply SIkkiSkillSlot::OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent)
{
	const TSharedPtr<FIkkiSkillDragOp> Operation = DragDropEvent.GetOperationAs<FIkkiSkillDragOp>();
	UIkkiSkillBar* Bar = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiSkillBar>() : nullptr;
	if (!Operation.IsValid() || !Bar)
	{
		return FReply::Unhandled();
	}
	if (!IsBarSlot())
	{
		// Une case de la barre lâchée sur la liste : on la retire de la barre.
		if (Operation->FromBarIndex != INDEX_NONE)
		{
			Bar->SetSlot(Classes, Operation->FromBarIndex, NAME_None);
		}
	}
	else if (Operation->FromBarIndex != INDEX_NONE)
	{
		Bar->SwapSlots(Classes, Operation->FromBarIndex, BarIndex);
	}
	else
	{
		Bar->SetSlot(Classes, BarIndex, Operation->SkillId);
	}
	return FReply::Handled();
}
