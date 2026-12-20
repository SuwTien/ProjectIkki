#include "UI/Inventory/SIkkiItemSlot.h"

#include "Inventory/IkkiItemCatalog.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	TSharedRef<SWidget> MakeIcon(const TAttribute<FSlateColor>& Color, const TAttribute<FText>& Text)
	{
		return SNew(SBox)
			.WidthOverride(SIkkiItemSlot::Size)
			.HeightOverride(SIkkiItemSlot::Size)
			[
				SNew(SBorder)
				.BorderImage(IkkiUiStyle::SolidBrush())
				.BorderBackgroundColor(Color)
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(Text).Font(IkkiUiStyle::ButtonFont()).ColorAndOpacity(FLinearColor::Black)
				]
			];
	}
}

TSharedRef<FIkkiItemDragOp> FIkkiItemDragOp::New(const FIkkiSlotRef& InSource, const FIkkiItemDefinition& Item)
{
	TSharedRef<FIkkiItemDragOp> Operation = MakeShared<FIkkiItemDragOp>();
	Operation->Source = InSource;
	Operation->Color = Item.Color;
	Operation->ShortName = SIkkiItemSlot::MakeShortName(Item.Name);
	Operation->Construct();
	return Operation;
}

TSharedPtr<SWidget> FIkkiItemDragOp::GetDefaultDecorator() const
{
	return MakeIcon(FSlateColor(Color), ShortName);
}

void SIkkiItemSlot::Construct(const FArguments& InArgs)
{
	Inventory = InArgs._Inventory;
	SlotRef = InArgs._SlotRef;

	ChildSlot
	[
		// Cadre sombre autour de l'icône.
		SNew(SBorder)
		.BorderImage(IkkiUiStyle::SolidBrush())
		.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.6f))
		.Padding(2.f)
		.ToolTipText(this, &SIkkiItemSlot::GetTooltip)
		[
			MakeIcon(TAttribute<FSlateColor>(this, &SIkkiItemSlot::GetIconColor), TAttribute<FText>(this, &SIkkiItemSlot::GetShortName))
		]
	];
}

FText SIkkiItemSlot::MakeShortName(const FString& Name)
{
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
	return Item ? FSlateColor(Item->Color) : FSlateColor(FLinearColor(1.f, 1.f, 1.f, 0.06f));
}

FText SIkkiItemSlot::GetShortName() const
{
	const FIkkiItemDefinition* Item = GetItem();
	return Item ? MakeShortName(Item->Name) : FText::GetEmpty();
}

FText SIkkiItemSlot::GetTooltip() const
{
	const FIkkiItemDefinition* Item = GetItem();
	if (!Item)
	{
		return FText::GetEmpty();
	}
	const FString ForClass = Item->AircraftClass == TEXT('*') ? FString(TEXT("tous")) : FString::Chr(Item->AircraftClass);
	return FText::FromString(FString::Printf(TEXT("%s\n%s niveau %d - avion : %s\nValeur %g - Prix %d\n%s"),
		*Item->Name, *UIkkiItemCatalog::GetTypeName(Item->Type), Item->Level, *ForClass, Item->Value, Item->Price, *Item->Description));
}

FReply SIkkiItemSlot::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && GetItem())
	{
		return FReply::Handled().DetectDrag(SharedThis(this), EKeys::LeftMouseButton);
	}
	return FReply::Unhandled();
}

FReply SIkkiItemSlot::OnDragDetected(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	const FIkkiItemDefinition* Item = GetItem();
	return Item ? FReply::Handled().BeginDragDrop(FIkkiItemDragOp::New(SlotRef, *Item)) : FReply::Unhandled();
}

FReply SIkkiItemSlot::OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent)
{
	const TSharedPtr<FIkkiItemDragOp> Operation = DragDropEvent.GetOperationAs<FIkkiItemDragOp>();
	UIkkiInventory* Owner = Inventory.Get();
	if (!Operation.IsValid() || !Owner)
	{
		return FReply::Unhandled();
	}
	Owner->Move(Operation->Source, SlotRef); // Refusé si le type ne va pas : l'objet reste à sa place.
	return FReply::Handled();
}
