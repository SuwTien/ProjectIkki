#include "UI/Inventory/SIkkiShipCompareView.h"

#include "Core/IkkiLevelText.h"
#include "Core/IkkiNumberText.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Inventory/IkkiShipSheets.h"
#include "Progression/IkkiProgressionRules.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float CompareValueWidth = 92.f;
	constexpr float CompareSmallWidth = 76.f;
	constexpr float CompareBarHeight = 6.f;
	/** Écart trop petit pour être affiché (un chiffre après la virgule). */
	constexpr float CompareMinGap = 0.05f;
	/** Vitesse, maniabilité et poids tournent autour de 100 : leur barre part de là pour que l'écart se voie. */
	constexpr float CompareFlightFloor = 50.f;

	/** Rendement montré pour ce nombre de points : pour un seul, les écarts entre vaisseaux seraient trop petits à lire. */
	constexpr int32 ComparePoints = 10;

	/** Une stat d'un vaisseau, prête à comparer. */
	struct FCompareStat
	{
		FString Name;
		float Value = 0.f;
		FString Unit;
		/** Valeur d'une barre vide. */
		float Floor = 0.f;
		/** Ce que rapportent ComparePoints points du pilote dans ce vaisseau ; 0 = pas une stat à points. */
		float PointsBonus = 0.f;
		bool bLowerIsBetter = false;
		/** Titre écrit au-dessus de la ligne, si elle ouvre un groupe. */
		FString Group;
	};

	/** Toujours les mêmes stats, dans le même ordre, quel que soit le vaisseau. */
	TArray<FCompareStat> DescribeSheet(const UIkkiShipSheets& Sheets, FName ShipId, const UIkkiProgressionRules& Rules)
	{
		const FIkkiShipSheet& Sheet = Sheets.Get(ShipId);
		TArray<FCompareStat> Stats;
		auto AddPointStat = [&](EIkkiStat Stat, const TCHAR* Group = TEXT(""))
		{
			const FIkkiStatDefinition& Definition = Rules.GetStat(Stat);
			Stats.Add({ Definition.Name, Sheet.GetBase(Stat), Definition.Unit, 0.f, Sheets.GetPointsBonus(ShipId, Stat, ComparePoints), false, Group });
		};
		AddPointStat(EIkkiStat::Attack, TEXT("Combat"));
		AddPointStat(EIkkiStat::Precision);
		AddPointStat(EIkkiStat::FireRate);
		AddPointStat(EIkkiStat::Health, TEXT("Survie"));
		AddPointStat(EIkkiStat::Shield);
		AddPointStat(EIkkiStat::Evasion);
		AddPointStat(EIkkiStat::Defense);
		Stats.Add({ TEXT("Vitesse"), Sheet.Speed, TEXT("%"), CompareFlightFloor, 0.f, false, TEXT("Vol et Flux") });
		Stats.Add({ TEXT("Maniabilit\u00E9"), Sheet.Handling, TEXT("%"), CompareFlightFloor });
		Stats.Add({ TEXT("Poids"), Sheet.Weight, FString(), CompareFlightFloor, 0.f, true });
		AddPointStat(EIkkiStat::Flux);
		Stats.Add({ TEXT("Recharge du Flux"), Sheet.FluxRecharge, TEXT("/s") });
		Stats.Add({ TEXT("Soins"), Sheet.Healing, TEXT("%") });
		return Stats;
	}

	TSharedRef<SWidget> MakeCompareCell(const FString& Text, const FSlateFontInfo& Font, const FLinearColor& Color, float Width)
	{
		return SNew(SBox).WidthOverride(Width).HAlign(HAlign_Right).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(Text)).Font(Font).ColorAndOpacity(Color)
			];
	}

	/** Une ligne : nom, écart, valeur, rendement des points. Sert aussi à l'en-tête. */
	TSharedRef<SWidget> MakeCompareLine(const FString& Name, const FString& Gap, const FLinearColor& GapColor, const FString& Value,
		const FString& Points, const FSlateFontInfo& Font)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(Name)).Font(Font).ColorAndOpacity(IkkiUiStyle::TextDim())
			]
			+ SHorizontalBox::Slot().AutoWidth()[ MakeCompareCell(Gap, IkkiUiStyle::SmallFont(), GapColor, CompareSmallWidth) ]
			+ SHorizontalBox::Slot().AutoWidth()[ MakeCompareCell(Value, Font, IkkiUiStyle::Text(), CompareValueWidth) ]
			+ SHorizontalBox::Slot().AutoWidth()[ MakeCompareCell(Points, IkkiUiStyle::SmallFont(), IkkiUiStyle::Pilot(), CompareSmallWidth) ];
	}

	/** Parts de 0 à 1 : la partie commune aux deux vaisseaux, puis l'écart en couleur. */
	TSharedRef<SWidget> MakeCompareBar(float Share, float OwnShare, const FLinearColor& GapColor)
	{
		const TSharedRef<SHorizontalBox> Bar = SNew(SHorizontalBox);
		auto AddShare = [&Bar](float Width, const FLinearColor& Color)
		{
			if (Width > 0.f)
			{
				Bar->AddSlot().FillWidth(Width)[ SNew(SBorder).BorderImage(IkkiUiStyle::SolidBrush()).BorderBackgroundColor(Color) ];
			}
		};
		AddShare(FMath::Min(Share, OwnShare), IkkiUiStyle::Accent());
		AddShare(FMath::Abs(Share - OwnShare), GapColor);
		AddShare(1.f - FMath::Max(Share, OwnShare), FLinearColor::Transparent);
		return SNew(SBox).HeightOverride(CompareBarHeight)
			[
				SNew(SBorder).BorderImage(IkkiUiStyle::SolidBrush()).BorderBackgroundColor(IkkiUiStyle::Background()).Padding(0.f)[ Bar ]
			];
	}
}

void SIkkiShipCompareView::Construct(const FArguments& InArgs)
{
	GameInstance = InArgs._GameInstance;
	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(IkkiUiStyle::ButtonBrush())
		.BorderBackgroundColor(IkkiUiStyle::Card().CopyWithNewOpacity(0.5f))
		.Padding(IkkiUiStyle::Spacing * 1.5f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("Stats du vaisseau"))).Font(IkkiUiStyle::HeadingFont()).ColorAndOpacity(IkkiUiStyle::Accent())
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, IkkiUiStyle::Spacing)
			[
				SNew(STextBlock).Text_Lambda([this]() { return CaptionText; }).Font(IkkiUiStyle::SmallFont()).ColorAndOpacity(IkkiUiStyle::TextDim())
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				MakeCompareLine(FString(), TEXT("\u00C9cart"), IkkiUiStyle::TextDim(), TEXT("Avion"), FString::Printf(TEXT("%d points"), ComparePoints), IkkiUiStyle::SmallFont())
			]
			+ SVerticalBox::Slot().FillHeight(1.f)
			[
				SNew(SScrollBox) + SScrollBox::Slot()[ SAssignNew(RowsBox, SVerticalBox) ]
			]
		]
	];
}

void SIkkiShipCompareView::Show(FName ShipId)
{
	RowsBox->ClearChildren();
	const UIkkiShipSheets* Sheets = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiShipSheets>() : nullptr;
	const UIkkiProgressionRules* Rules = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiProgressionRules>() : nullptr;
	const UIkkiInventory* Inventory = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiInventory>() : nullptr;
	const UIkkiItemCatalog* Catalog = GameInstance.IsValid() ? GameInstance->GetSubsystem<UIkkiItemCatalog>() : nullptr;
	if (!Sheets || !Rules || !Inventory || !Catalog)
	{
		return;
	}
	const FName OwnId = Inventory->GetCurrentShipId();
	const FIkkiItemDefinition* OwnShip = Catalog->Find(OwnId);
	CaptionText = FText::FromString(OwnShip && OwnId != ShipId
		? FString::Printf(TEXT("Compar\u00E9 \u00E0 ton %s %s, sans pi\u00E8ces ni points"), *OwnShip->Name, *IkkiLevelText::Make(OwnShip->Level))
		: FString(TEXT("C'est le mod\u00E8le que tu pilotes")));

	const TArray<FCompareStat> Stats = DescribeSheet(*Sheets, ShipId, *Rules);
	const TArray<FCompareStat> OwnStats = DescribeSheet(*Sheets, OwnId, *Rules);

	// Bouts de chaque barre : le moins bon et le meilleur de tous les vaisseaux.
	TArray<FFloatInterval> Ranges;
	for (const FCompareStat& Stat : Stats)
	{
		Ranges.Add(FFloatInterval(Stat.Floor, Stat.Floor));
	}
	for (const FIkkiItemDefinition& Item : Catalog->GetAll())
	{
		if (Item.Type == EIkkiItemType::Ship)
		{
			const TArray<FCompareStat> Others = DescribeSheet(*Sheets, Item.Id, *Rules);
			for (int32 Index = 0; Index < Others.Num(); ++Index)
			{
				Ranges[Index].Include(Others[Index].Value);
			}
		}
	}

	for (int32 Index = 0; Index < Stats.Num(); ++Index)
	{
		const FCompareStat& Stat = Stats[Index];
		const float Gap = Stat.Value - OwnStats[Index].Value;
		const FLinearColor GapColor = (Gap > 0.f) != Stat.bLowerIsBetter ? IkkiUiStyle::Gain() : IkkiUiStyle::Loss();
		auto GetShare = [&Range = Ranges[Index]](float Value)
		{
			return Range.Size() > 0.f ? FMath::Clamp((Value - Range.Min) / Range.Size(), 0.f, 1.f) : 0.f;
		};
		if (!Stat.Group.IsEmpty())
		{
			RowsBox->AddSlot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
			[
				SNew(STextBlock).Text(FText::FromString(Stat.Group)).Font(IkkiUiStyle::SmallFont()).ColorAndOpacity(IkkiUiStyle::Accent())
			];
		}
		RowsBox->AddSlot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
		[
			MakeCompareLine(Stat.Name, FMath::Abs(Gap) < CompareMinGap ? FString() : IkkiNumberText::MakeSigned(Gap), GapColor,
				IkkiNumberText::Make(Stat.Value) + (Stat.Unit.IsEmpty() ? FString() : TEXT(" ") + Stat.Unit),
				Stat.PointsBonus > 0.f ? IkkiNumberText::MakeSigned(Stat.PointsBonus) : FString(), IkkiUiStyle::BodyFont())
		];
		RowsBox->AddSlot().AutoHeight().Padding(0.f, 1.f, 0.f, 0.f)[ MakeCompareBar(GetShare(Stat.Value), GetShare(OwnStats[Index].Value), GapColor) ];
	}
}
