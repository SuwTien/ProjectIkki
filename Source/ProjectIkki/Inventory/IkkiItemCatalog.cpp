#include "Inventory/IkkiItemCatalog.h"

#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiItems, Log, All);

namespace
{
	/** Colonnes attendues (dans cet ordre) : Id;Nom;Classe;Niveau;Valeur;Prix;Couleur;Description */
	enum EColumn : int32 { Id, Name, Class, Level, Value, Price, Color, Description, ColumnCount };

	/** Fichier de chaque type, dans l'ordre de EIkkiItemType. */
	const TCHAR* const TypeFiles[] = { TEXT("Canons.csv"), TEXT("Missiles.csv"), TEXT("Moteurs.csv"), TEXT("Blindages.csv"), TEXT("Electronique.csv") };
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

	TArray<FString> SplitLine(const FString& Line, TCHAR Separator)
	{
		// Découpe simple, avec les guillemets d'Excel (« "texte; avec séparateur" »).
		TArray<FString> Fields;
		FString Current;
		bool bQuoted = false;
		for (int32 Index = 0; Index < Line.Len(); ++Index)
		{
			const TCHAR Char = Line[Index];
			if (Char == TEXT('"'))
			{
				if (bQuoted && Index + 1 < Line.Len() && Line[Index + 1] == TEXT('"'))
				{
					Current.AppendChar(TEXT('"'));
					++Index;
				}
				else
				{
					bQuoted = !bQuoted;
				}
			}
			else if (Char == Separator && !bQuoted)
			{
				Fields.Add(Current.TrimStartAndEnd());
				Current.Reset();
			}
			else
			{
				Current.AppendChar(Char);
			}
		}
		Fields.Add(Current.TrimStartAndEnd());
		return Fields;
	}
}

void UIkkiItemCatalog::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	for (int32 Index = 0; Index < static_cast<int32>(EIkkiItemType::Count); ++Index)
	{
		LoadFromFile(FPaths::ProjectDir() / TEXT("Data/Objets") / TypeFiles[Index], static_cast<EIkkiItemType>(Index));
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
	case EIkkiItemType::Armor: return TEXT("Blindage");
	case EIkkiItemType::Electronics: return TEXT("\u00C9lectronique");
	default: return FString();
	}
}

void UIkkiItemCatalog::LoadFromFile(const FString& Path, EIkkiItemType Type)
{
	FString Content;
	if (!FFileHelper::LoadFileToString(Content, *Path))
	{
		UE_LOG(LogIkkiItems, Warning, TEXT("Fichier des objets introuvable : %s"), *Path);
		return;
	}

	TArray<FString> Lines;
	Content.ParseIntoArrayLines(Lines);
	if (Lines.Num() < 2)
	{
		return;
	}

	// Excel en français enregistre avec « ; », en anglais avec « , » : on regarde la ligne d'en-tête.
	const TCHAR Separator = Lines[0].Contains(TEXT(";")) ? TEXT(';') : TEXT(',');

	for (int32 LineIndex = 1; LineIndex < Lines.Num(); ++LineIndex)
	{
		const TArray<FString> Fields = SplitLine(Lines[LineIndex], Separator);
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
		Item.Value = FCString::Atof(*Fields[Value].Replace(TEXT(","), TEXT(".")));
		Item.Price = FCString::Atoi(*Fields[Price]);
		Item.Color = FLinearColor::FromSRGBColor(FColor::FromHex(Fields[Color]));
		Item.Description = Fields.IsValidIndex(Description) ? Fields[Description] : FString();

		if (IndexById.Contains(Item.Id))
		{
			UE_LOG(LogIkkiItems, Warning, TEXT("%s ligne %d : identifiant en double %s"), *Path, LineIndex + 1, *Fields[Id]);
			continue;
		}
		IndexById.Add(Item.Id, Items.Add(Item));
	}
	UE_LOG(LogIkkiItems, Log, TEXT("%d objets lus dans %s"), Items.Num(), *Path);
}
