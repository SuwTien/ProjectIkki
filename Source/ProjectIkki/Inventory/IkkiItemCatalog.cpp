#include "Inventory/IkkiItemCatalog.h"

#include "Core/IkkiCsv.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiItems, Log, All);

namespace
{
	/** Colonnes attendues (dans cet ordre) : Id;Nom;Classe;Niveau;Valeur;Prix;Couleur;Description;Icone;Lettres;Avion;Teinte (les quatre dernières facultatives ; Avion et Teinte : vaisseaux seulement) */
	enum EColumn : int32 { Id, Name, Class, Level, Value, Price, Color, Description, IconColumn, LettersColumn, HullColumn, TintColumn, ColumnCount };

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
		Item.Hull = Fields.IsValidIndex(HullColumn) && !Fields[HullColumn].IsEmpty() ? FName(*Fields[HullColumn]) : NAME_None;
		Item.Tint = Fields.IsValidIndex(TintColumn) && !Fields[TintColumn].IsEmpty() ? FLinearColor::FromSRGBColor(FColor::FromHex(Fields[TintColumn])) : FLinearColor::White;

		if (IndexById.Contains(Item.Id))
		{
			UE_LOG(LogIkkiItems, Warning, TEXT("%s ligne %d : identifiant en double %s"), *Path, RowIndex + 2, *Fields[Id]);
			continue;
		}
		IndexById.Add(Item.Id, Items.Add(Item));
	}
	UE_LOG(LogIkkiItems, Log, TEXT("%d objets lus dans %s"), Items.Num(), *Path);
}
