#include "UI/NameTags/IkkiNameTagRules.h"

#include "Core/IkkiCsv.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiNameTags, Log, All);

namespace
{
	/** Colonnes d'Etiquettes.csv, dans cet ordre. */
	enum ENameTagColumn : int32 { TagColKind, TagColNearSize, TagColFarSize, TagColNear, TagColFar, TagColMax, TagColHeight, TagColumnCount };

	constexpr float NameTagMetersToCm = 100.f;
	constexpr float NameTagMinSize = 6.f;

	bool ParseNameTagKind(const FString& Field, EIkkiNameTagKind& OutKind)
	{
		const FString Upper = Field.ToUpper();
		if (Upper == TEXT("VILLE"))
		{
			OutKind = EIkkiNameTagKind::TownPlayer;
			return true;
		}
		if (Upper == TEXT("VOL"))
		{
			OutKind = EIkkiNameTagKind::FlyingPlayer;
			return true;
		}
		OutKind = EIkkiNameTagKind::Mob;
		return Upper == TEXT("MOB");
	}
}

void UIkkiNameTagRules::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ReadSettings();
	ReadLevelColors();
}

void UIkkiNameTagRules::ReadSettings()
{
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Etiquettes.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		EIkkiNameTagKind Kind;
		if (Fields.Num() < TagColumnCount || !ParseNameTagKind(Fields[TagColKind], Kind))
		{
			UE_LOG(LogIkkiNameTags, Warning, TEXT("Etiquettes.csv : ligne ignor\u00E9e (%s)"), Fields.IsEmpty() ? TEXT("") : *Fields[0]);
			continue;
		}
		FIkkiNameTagSettings Tag;
		Tag.NearSize = FMath::Max(NameTagMinSize, IkkiCsv::ParseFloat(Fields[TagColNearSize]));
		Tag.FarSize = FMath::Max(NameTagMinSize, IkkiCsv::ParseFloat(Fields[TagColFarSize]));
		Tag.NearDistance = FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[TagColNear]) * NameTagMetersToCm);
		Tag.FarDistance = FMath::Max(Tag.NearDistance + 1.f, IkkiCsv::ParseFloat(Fields[TagColFar]) * NameTagMetersToCm);
		Tag.MaxDistance = FMath::Max(1.f, IkkiCsv::ParseFloat(Fields[TagColMax]) * NameTagMetersToCm);
		Tag.Height = IkkiCsv::ParseFloat(Fields[TagColHeight]) * NameTagMetersToCm;
		SettingsByKind.Add(Kind, Tag);
	}
}

void UIkkiNameTagRules::ReadLevelColors()
{
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("CouleursNiveau.csv")), Rows);
	for (const TArray<FString>& Fields : Rows)
	{
		if (Fields.Num() >= 2 && !Fields[0].IsEmpty())
		{
			LevelColors.Emplace(FCString::Atoi(*Fields[0]), FLinearColor::FromSRGBColor(FColor::FromHex(Fields[1])));
		}
	}
	LevelColors.Sort([](const TPair<int32, FLinearColor>& A, const TPair<int32, FLinearColor>& B) { return A.Key < B.Key; });
}

const FIkkiNameTagSettings& UIkkiNameTagRules::GetSettings(EIkkiNameTagKind Kind) const
{
	static const FIkkiNameTagSettings Fallback;
	const FIkkiNameTagSettings* Found = SettingsByKind.Find(Kind);
	return Found ? *Found : Fallback;
}

FLinearColor UIkkiNameTagRules::GetLevelColor(int32 LevelGap) const
{
	FLinearColor Color = LevelColors.IsEmpty() ? FLinearColor::White : LevelColors[0].Value;
	for (const TPair<int32, FLinearColor>& Line : LevelColors)
	{
		if (Line.Key <= LevelGap)
		{
			Color = Line.Value;
		}
	}
	return Color;
}
