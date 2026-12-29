#include "UI/Inventory/SIkkiItemSlot.h"

#include "Core/IkkiLevelText.h"
#include "Inventory/IkkiItemCatalog.h"
#include "UI/Inventory/IkkiItemInfo.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/Kit/SIkkiIcon.h"
#include "UI/Kit/SIkkiInfoToolTip.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** Objet écarté par le filtre du sac. */
	constexpr float SlotHiddenOpacity = 0.2f;
}

TSharedRef<SWidget> SIkkiItemSlot::MakeIcon(const TAttribute<FSlateColor>& Color, const TAttribute<FText>& Text,
	const TAttribute<FName>& IconName, const TAttribute<FText>& BottomText, const TAttribute<FText>& TopLeftText)
{
	return SNew(SIkkiIcon)
		.Size(SIkkiItemSlot::Size)
		.Color(Color)
		.ShortName(Text)
		.IconName(IconName)
		.BottomText(BottomText)
		.TopLeftText(TopLeftText);
}

TSharedRef<FIkkiItemDragOp> FIkkiItemDragOp::New(const FIkkiSlotRef& InSource, const FIkkiItemDefinition& Item)
{
	TSharedRef<FIkkiItemDragOp> Operation = MakeShared<FIkkiItemDragOp>();
	Operation->Source = InSource;
	Operation->Color = Item.Color;
	Operation->ShortName = SIkkiItemSlot::MakeShortName(Item.Name, Item.Letters);
	Operation->IconName = Item.Icon;
	Operation->Construct();
	return Operation;
}

TSharedPtr<SWidget> FIkkiItemDragOp::GetDefaultDecorator() const
{
	return SIkkiItemSlot::MakeIcon(FSlateColor(Color), ShortName, IconName);
}

void SIkkiItemSlot::Construct(const FArguments& InArgs)
{
	Inventory = InArgs._Inventory;
	SlotRef = InArgs._SlotRef;
	bAllowSell = InArgs._AllowSell;
	bChestOpen = InArgs._ChestOpen;
	bCanEquip = InArgs._CanEquip;
	OnHovered = InArgs._OnHovered;
	IsShown = InArgs._IsShown;
	if (IsShown)
	{
		SetColorAndOpacity(TAttribute<FLinearColor>::CreateLambda([this]()
		{
			const FIkkiItemDefinition* Item = GetItem();
			return FLinearColor(1.f, 1.f, 1.f, Item && !IsShown(*Item) ? SlotHiddenOpacity : 1.f);
		}));
	}

	ChildSlot
	[
		// Cadre sombre autour de l'icône.
		SNew(SBorder)
		.BorderImage(IkkiUiStyle::SolidBrush())
		.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.6f))
		.Padding(2.f)
		.ToolTip(SIkkiInfoToolTip::Make(FIkkiOnMakeInfo::CreateSP(this, &SIkkiItemSlot::MakeInfo)))
		[
			// Nombre d'une pile de matériaux en bas de l'icône.
			MakeIcon(TAttribute<FSlateColor>(this, &SIkkiItemSlot::GetIconColor), TAttribute<FText>(this, &SIkkiItemSlot::GetShortName),
				TAttribute<FName>::CreateLambda([this]() { const FIkkiItemDefinition* Item = GetItem(); return Item ? Item->Icon : FName(); }),
				TAttribute<FText>(this, &SIkkiItemSlot::GetBottomText), TAttribute<FText>(this, &SIkkiItemSlot::GetBonusText))
		]
	];
}

FText SIkkiItemSlot::GetBottomText() const
{
	// Équipement : son niveau ; matériaux : la quantité de la pile.
	const FIkkiItemDefinition* Item = GetItem();
	if (Item && Item->Type < EIkkiItemType::Material)
	{
		return FText::FromString(IkkiLevelText::Make(Item->Level));
	}
	const UIkkiInventory* Owner = Inventory.Get();
	const int32 Count = Owner ? Owner->GetCount(SlotRef) : 0;
	return Count > 1 ? FText::AsNumber(Count) : FText::GetEmpty();
}

FText SIkkiItemSlot::GetBonusText() const
{
	const FIkkiItemBonuses Bonuses = Inventory.IsValid() ? Inventory->GetInstance(SlotRef).Bonuses : FIkkiItemBonuses();
	FString Text = FString(Bonuses.Prefix.IsNone() ? TEXT("") : TEXT("*")) + (Bonuses.Suffix.IsNone() ? TEXT("") : TEXT("*"));
	if (!Bonuses.Enchants.IsEmpty())
	{
		Text += FString::Printf(TEXT("+%d"), Bonuses.Enchants.Num());
	}
	return FText::FromString(Text);
}

FText SIkkiItemSlot::MakeShortName(const FString& Name, const FString& Letters)
{
	if (!Letters.IsEmpty())
	{
		return Letters == TEXT("-") ? FText::GetEmpty() : FText::FromString(Letters);
	}
	TArray<FString> Words;
	Name.ParseIntoArrayWS(Words);
	FString Initials;
	for (const FString& Word : Words)
	{
		if (Initials.Len() < 2 && Word.Len() > 2)
		{
			Initials.AppendChar(FChar::ToUpper(Word[0]));
		}
	}
	return FText::FromString(Initials);
}

const FIkkiItemDefinition* SIkkiItemSlot::GetItem() const
{
	const UIkkiInventory* Owner = Inventory.Get();
	return Owner ? Owner->GetItem(SlotRef) : nullptr;
}

FSlateColor SIkkiItemSlot::GetIconColor() const
{
	const FIkkiItemDefinition* Item = GetItem();
	if (!Item)
	{
		return FSlateColor(FLinearColor(1.f, 1.f, 1.f, 0.06f));
	}
	// Objet d'une autre classe : grisé (on ne peut pas le monter).
	return FSlateColor(FitsAircraft(*Item) ? Item->Color : Item->Color.Desaturate(0.8f) * FLinearColor(0.5f, 0.5f, 0.5f, 0.5f));
}

bool SIkkiItemSlot::FitsAircraft(const FIkkiItemDefinition& Item) const
{
	const UIkkiInventory* Owner = Inventory.Get();
	return !Owner || Owner->FitsAircraft(Item);
}

FText SIkkiItemSlot::GetShortName() const
{
	const FIkkiItemDefinition* Item = GetItem();
	return Item ? MakeShortName(Item->Name, Item->Letters) : FText::GetEmpty();
}

TOptional<FIkkiInfoCard> SIkkiItemSlot::MakeInfo() const
{
	const FIkkiItemDefinition* Item = GetItem();
	if (!Item)
	{
		return TOptional<FIkkiInfoCard>();
	}
	const FIkkiItemBonuses Bonuses = Inventory->GetInstance(SlotRef).Bonuses;
	FIkkiInfoCard Info = IkkiItemInfo::Make(*Item, Inventory.Get(), &Bonuses);
	// Ce qu'on peut faire de l'objet dans cette case.
	const bool bPart = Item->Type < EIkkiItemType::Material && Item->Type != EIkkiItemType::Ship;
	if (SlotRef.IsEquipment())
	{
		Info.Notes.Add({ TEXT("Mont\u00E9 sur ton avion") });
	}
	else if (bChestOpen)
	{
		Info.Notes.Add({ TEXT("Double-clic : passer de l'autre c\u00F4t\u00E9") });
	}
	else if (bPart && FitsAircraft(*Item))
	{
		Info.Notes.Add({ bCanEquip ? TEXT("Double-clic : monter cette pi\u00E8ce") : TEXT("\u00C0 monter en ville ou sur un pad") });
	}
	if (bAllowSell && !SlotRef.IsEquipment())
	{
		Info.Notes.Add({ FString::Printf(TEXT("Clic droit : vendre pour %d cr\u00E9dits"), UIkkiInventory::GetSellPrice(*Item)) });
	}
	return Info;
}

void SIkkiItemSlot::OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	SCompoundWidget::OnMouseEnter(MyGeometry, MouseEvent);
	OnHovered.ExecuteIfBound(SlotRef, true);
}

void SIkkiItemSlot::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	SCompoundWidget::OnMouseLeave(MouseEvent);
	OnHovered.ExecuteIfBound(SlotRef, false);
}

FReply SIkkiItemSlot::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && GetItem())
	{
		return FReply::Handled().DetectDrag(SharedThis(this), EKeys::LeftMouseButton);
	}
	if (MouseEvent.GetEffectingButton() == EKeys::RightMouseButton && bAllowSell && !SlotRef.IsEquipment() && Inventory.IsValid())
	{
		Inventory->SellOne(SlotRef);
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

FReply SIkkiItemSlot::OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	// Fenêtre du coffre : double-clic = l'objet passe en face (sac ou coffre).
	if (bChestOpen && MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && Inventory.IsValid())
	{
		Inventory->Transfer(SlotRef);
		return FReply::Handled();
	}
	// Double-clic sur un objet du sac : il se monte dans la case de son type (l'objet monté repart à sa place dans le sac).
	const FIkkiItemDefinition* Item = GetItem();
	UIkkiInventory* Owner = Inventory.Get();
	const int32 TypeIndex = Item ? static_cast<int32>(Item->Type) : INDEX_NONE;
	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton || SlotRef.IsEquipment() || !Owner || TypeIndex < 0 || TypeIndex >= IkkiEquipmentSlotCount)
	{
		return FReply::Unhandled();
	}
	FIkkiSlotRef Equipment;
	Equipment.Place = EIkkiSlotPlace::Equipment;
	Equipment.Index = TypeIndex;
	MoveItem(SlotRef, Equipment);
	return FReply::Handled();
}

FReply SIkkiItemSlot::OnDragDetected(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	const FIkkiItemDefinition* Item = GetItem();
	return Item ? FReply::Handled().BeginDragDrop(FIkkiItemDragOp::New(SlotRef, *Item)) : FReply::Unhandled();
}

FReply SIkkiItemSlot::OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent)
{
	const TSharedPtr<FIkkiItemDragOp> Operation = DragDropEvent.GetOperationAs<FIkkiItemDragOp>();
	if (!Operation.IsValid())
	{
		return FReply::Unhandled();
	}
	MoveItem(Operation->Source, SlotRef);
	return FReply::Handled();
}

void SIkkiItemSlot::MoveItem(const FIkkiSlotRef& From, const FIkkiSlotRef& To)
{
	const bool bTouchesAircraft = From.IsEquipment() || To.IsEquipment();
	if (Inventory.IsValid() && (bCanEquip || !bTouchesAircraft))
	{
		Inventory->Move(From, To); // Refusé si ça ne va pas (classe, type) : l'objet reste à sa place.
	}
}
