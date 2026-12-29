#include "Inventory/IkkiItemCatalog.h"

#include "Core/IkkiCsv.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiItems, Log, All);

namespace
{
	/** Colonnes attendues (dans cet ordre) : Id;Nom;Classe;Niveau;Valeur;Prix;Couleur;Description;Icone;Lettres (les deux dernières facultatives), puis celles du type. */
	enum EColumn : int32 { Id, Name, Class, Level, Value, Price, Color, Description, IconColumn, LettersColumn, FirstTypeColumn };

	/** Suite des colonnes pour un vaisseau : Avion;Teinte. */
	enum EShipColumn : int32 { HullColumn = FirstTypeColumn, TintColumn };

	/** Suite pour une arme : Tirs;Munitions;Toucher;Portee;Angle, puis Cadence (canon) ou Recharge;Vitesse;Braquage;Explosion (missile). */
	enum EWeaponColumn : int32 { ShotsColumn = FirstTypeColumn, RoundsColumn, HitChanceColumn, RangeColumn, AngleColumn, FireRateColumn, ReloadColumn = FireRateColumn, SpeedColumn, TurnRateColumn, BlastRadiusColumn };

	/** Suite pour un moteur : VitBasse;VitHaute;VitBoost;ManBasse;ManNormale;ManHaute;ManBoost;DureeBoost;RechargeBoost (la vitesse normale est la Valeur). */
	enum EEngineColumn : int32 { SlowSpeedColumn = FirstTypeColumn, FastSpeedColumn, BoostSpeedColumn, SlowTurnColumn, NormalTurnColumn, FastTurnColumn, BoostTurnColumn, BoostTimeColumn, BoostReloadColumn };

	/** Suite pour une pièce électronique : PorteeCanon;PorteeMissile. */
	enum ERadarColumn : int32 { RadarCannonColumn = FirstTypeColumn, RadarMissileColumn };

	/** Fichier de chaque type, dans l'ordre de EIkkiItemType. */
	const TCHAR* const TypeFiles[] = { TEXT("Canons.csv"), TEXT("Missiles.csv"), TEXT("Moteurs.csv"), TEXT("Vaisseaux.csv"), TEXT("Electronique.csv"), TEXT("Materiaux.csv") };
	static_assert(UE_ARRAY_COUNT(TypeFiles) == static_cast<int32>(EIkkiItemType::Count), "Un fichier par type d'objet");

	/** Colonne Classe : « * » (ou vide) = tous, sinon les lettres C, B, S, T reconnues (« CBS », « C B S », « c,b,s »). */
	FString ReadClasses(const FString& Field)
	{
		FString Classes;
		for (const TCHAR Char : Field.ToUpper())
		{
			if (IkkiAircraftClass::IsValid(Char) && !Classes.Contains(FString::Chr(Char)))
			{
				Classes.AppendChar(Char);
			}
		}
		return Classes.IsEmpty() ? FString(TEXT("*")) : Classes;
	}

	/** Nombre d'une colonne facultative : Value ne change pas si la colonne manque ou est vide. Jamais sous Min. */
	void ReadItemNumber(const TArray<FString>& Fields, int32 Column, float Min, float& Value)
	{
		if (Fields.IsValidIndex(Column) && !Fields[Column].IsEmpty())
		{
			Value = FMath::Max(Min, IkkiCsv::ParseFloat(Fields[Column]));
		}
	}

	FIkkiWeaponStats ReadWeapon(const TArray<FString>& Fields, EIkkiItemType Type)
	{
		FIkkiWeaponStats Weapon;
		float Shots = Weapon.Shots;
		float Rounds = Weapon.Rounds;
		ReadItemNumber(Fields, ShotsColumn, 1.f, Shots);
		ReadItemNumber(Fields, RoundsColumn, 1.f, Rounds);
		Weapon.Shots = FMath::RoundToInt(Shots);
		Weapon.Rounds = FMath::RoundToInt(Rounds);
		ReadItemNumber(Fields, HitChanceColumn, 0.f, Weapon.HitChance);
		ReadItemNumber(Fields, RangeColumn, 1.f, Weapon.Range);
		ReadItemNumber(Fields, AngleColumn, 0.5f, Weapon.Angle);
		if (Type == EIkkiItemType::Cannon)
		{
			ReadItemNumber(Fields, FireRateColumn, 0.1f, Weapon.FireRate);
		}
		else
		{
			ReadItemNumber(Fields, ReloadColumn, 0.1f, Weapon.Reload);
			ReadItemNumber(Fields, SpeedColumn, 1.f, Weapon.Speed);
			ReadItemNumber(Fields, TurnRateColumn, 0.f, Weapon.TurnRate);
			ReadItemNumber(Fields, BlastRadiusColumn, 0.f, Weapon.BlastRadius);
		}
		return Weapon;
	}

	FIkkiEngineStats ReadEngine(const TArray<FString>& Fields)
	{
		FIkkiEngineStats Engine;
		ReadItemNumber(Fields, SlowSpeedColumn, 0.f, Engine.SlowSpeed);
		ReadItemNumber(Fields, FastSpeedColumn, 1.f, Engine.FastSpeed);
		ReadItemNumber(Fields, BoostSpeedColumn, 1.f, Engine.BoostSpeed);
		ReadItemNumber(Fields, SlowTurnColumn, 1.f, Engine.SlowTurn);
		ReadItemNumber(Fields, NormalTurnColumn, 1.f, Engine.NormalTurn);
		ReadItemNumber(Fields, FastTurnColumn, 1.f, Engine.FastTurn);
		ReadItemNumber(Fields, BoostTurnColumn, 1.f, Engine.BoostTurn);
		ReadItemNumber(Fields, BoostTimeColumn, 0.1f, Engine.BoostTime);
		ReadItemNumber(Fields, BoostReloadColumn, 0.1f, Engine.BoostReload);
		return Engine;
	}
}

void UIkkiItemCatalog::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	for (int32 Index = 0; Index < static_cast<int32>(EIkkiItemType::Count); ++Index)
	{
		LoadFromFile(IkkiCsv::GetDataPath(FString(TEXT("Objets/")) + TypeFiles[Index]), static_cast<EIkkiItemType>(Index));
	}
}

const FIkkiItemDefinition* UIkkiItemCatalog::Find(FName Id) const
{
	const int32* Index = IndexById.Find(Id);
	return Index ? &Items[*Index] : nullptr;
}

FString UIkkiItemCatalog::GetTypeName(EIkkiItemType Type)
{
	switch (Type)
	{
	case EIkkiItemType::Cannon: return TEXT("Canon");
	case EIkkiItemType::Missile: return TEXT("Missile");
	case EIkkiItemType::Engine: return TEXT("Moteur");
	case EIkkiItemType::Ship: return TEXT("Vaisseau");
	case EIkkiItemType::Electronics: return TEXT("\u00C9lectronique");
	case EIkkiItemType::Material: return TEXT("Mat\u00E9riaux");
	default: return FString();
	}
}

TArray<EIkkiItemType> UIkkiItemCatalog::ReadTypes(const FString& Field)
{
	static const TMap<FString, EIkkiItemType> Words = {
		{ TEXT("CANON"), EIkkiItemType::Cannon }, { TEXT("MISSILE"), EIkkiItemType::Missile }, { TEXT("MOTEUR"), EIkkiItemType::Engine },
		{ TEXT("VAISSEAU"), EIkkiItemType::Ship }, { TEXT("ELECTRONIQUE"), EIkkiItemType::Electronics }, { TEXT("MATERIAUX"), EIkkiItemType::Material } };
	TArray<EIkkiItemType> Types;
	TArray<FString> Fragments;
	Field.ParseIntoArray(Fragments, TEXT("+"));
	for (const FString& Fragment : Fragments)
	{
		if (const EIkkiItemType* Type = Words.Find(Fragment.TrimStartAndEnd().ToUpper()))
		{
			Types.AddUnique(*Type);
		}
		else
		{
			UE_LOG(LogIkkiItems, Warning, TEXT("Type d'objet « %s » inconnu"), *Fragment);
		}
	}
	return Types;
}

void UIkkiItemCatalog::LoadFromFile(const FString& Path, EIkkiItemType Type)
{
	TArray<TArray<FString>> Rows;
	IkkiCsv::ReadRows(Path, Rows);
	for (int32 RowIndex = 0; RowIndex < Rows.Num(); ++RowIndex)
	{
		const TArray<FString>& Fields = Rows[RowIndex];
		if (Fields.Num() < Description || Fields[Id].IsEmpty())
		{
			continue; // Ligne vide ou incomplète.
		}

		FIkkiItemDefinition Item;
		Item.Id = FName(*Fields[Id]);
		Item.Name = Fields[Name];
		Item.AircraftClasses = ReadClasses(Fields[Class]);
		Item.Type = Type;
		Item.Level = FMath::Max(1, FCString::Atoi(*Fields[Level]));
		Item.Value = IkkiCsv::ParseFloat(Fields[Value]);
		Item.Price = FCString::Atoi(*Fields[Price]);
		Item.Color = FLinearColor::FromSRGBColor(FColor::FromHex(Fields[Color]));
		Item.Description = Fields.IsValidIndex(Description) ? Fields[Description] : FString();
		Item.Icon = Fields.IsValidIndex(IconColumn) && !Fields[IconColumn].IsEmpty() ? FName(*Fields[IconColumn]) : NAME_None;
		Item.Letters = Fields.IsValidIndex(LettersColumn) ? Fields[LettersColumn].TrimStartAndEnd() : FString();
		if (Type == EIkkiItemType::Ship)
		{
			Item.Hull = Fields.IsValidIndex(HullColumn) && !Fields[HullColumn].IsEmpty() ? FName(*Fields[HullColumn]) : NAME_None;
			Item.Tint = Fields.IsValidIndex(TintColumn) && !Fields[TintColumn].IsEmpty() ? FLinearColor::FromSRGBColor(FColor::FromHex(Fields[TintColumn])) : FLinearColor::White;
		}
		else if (Type == EIkkiItemType::Cannon || Type == EIkkiItemType::Missile)
		{
			Item.Weapon = ReadWeapon(Fields, Type);
		}
		else if (Type == EIkkiItemType::Engine)
		{
			Item.Engine = ReadEngine(Fields);
		}
		else if (Type == EIkkiItemType::Electronics)
		{
			ReadItemNumber(Fields, RadarCannonColumn, 1.f, Item.Radar.CannonRange);
			ReadItemNumber(Fields, RadarMissileColumn, 1.f, Item.Radar.MissileRange);
		}

		if (IndexById.Contains(Item.Id))
		{
			UE_LOG(LogIkkiItems, Warning, TEXT("%s ligne %d : identifiant en double %s"), *Path, RowIndex + 2, *Fields[Id]);
			continue;
		}
		IndexById.Add(Item.Id, Items.Add(Item));
	}
	UE_LOG(LogIkkiItems, Log, TEXT("%d objets lus dans %s"), Items.Num(), *Path);
}
