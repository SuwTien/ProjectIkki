#pragma once

#include "CoreMinimal.h"

/** Type d'emplacement d'un objet : où il se monte sur l'avion. */
enum class EIkkiItemType : uint8
{
	Cannon,
	Missile,
	Engine,
	/** Vaisseau : il donne la classe. S'achète, se garde au hangar et ne va jamais dans le sac. */
	Ship,
	Electronics,
	/** Matériau de fabrication (atelier) : ne se monte pas, s'empile dans le sac. Toujours après les types montables. */
	Material,
	Count
};

/** Nombre de cases d'équipement : une par type montable (tous les types avant Material). */
inline constexpr int32 IkkiEquipmentSlotCount = static_cast<int32>(EIkkiItemType::Material);

/** Vrai si une liste de classes (« T », « CBS » ou * pour toutes) contient cette classe. Objets et compétences. */
inline bool IkkiClassListFits(const FString& Classes, TCHAR Class)
{
	int32 Unused;
	return Classes == TEXT("*") || Classes.FindChar(Class, Unused);
}

/** Un objet du jeu, tel que décrit par une ligne d'une liste de Data/Objets/ (une liste par type). */
struct FIkkiItemDefinition
{
	FName Id;
	FString Name;
	/** Classes d'avion à qui l'objet est destiné : une ou plusieurs lettres (« T », « CBS »), ou * pour tous. */
	FString AircraftClasses = TEXT("*");
	EIkkiItemType Type = EIkkiItemType::Cannon;
	/** Niveau de l'objet (1 = de base). */
	int32 Level = 1;
	/** Valeur principale (dégâts, vitesse, protection...), selon le type. */
	float Value = 0.f;
	int32 Price = 0;
	/** Couleur de l'icône (fond, ou teinte de l'image). */
	FLinearColor Color = FLinearColor::White;
	FString Description;
	/** Image de l'icône : Data/Icones/<Icon>.png (colonne Icone ; vide = initiales). */
	FName Icon;
	/** Lettres écrites sur l'icône (colonne Lettres ; vide = initiales du nom, « - » = aucune). */
	FString Letters;
	/** Vaisseaux : modèle 3D affiché, un Id de Data/Avions.csv (colonne Avion). */
	FName Hull;

	/** Vrai si un avion de cette classe peut monter l'objet. */
	bool FitsClass(TCHAR Class) const { return IkkiClassListFits(AircraftClasses, Class); }
};

/** Classes d'avions : C chasseur, B bombardier, S support, T tank (CONCEPTION.md section 4). */
namespace IkkiAircraftClass
{
	/** Dans l'ordre préféré de Ced : chasseur, bombardier, tank, support. */
	inline constexpr TCHAR All[] = { TEXT('C'), TEXT('B'), TEXT('T'), TEXT('S') };
	inline constexpr TCHAR Default = TEXT('C');

	inline bool IsValid(TCHAR Class)
	{
		for (TCHAR Known : All)
		{
			if (Known == Class)
			{
				return true;
			}
		}
		return false;
	}

	/** Nom affiché d'une classe (« chasseur »...). */
	inline FString GetName(TCHAR Class)
	{
		switch (Class)
		{
		case TEXT('C'): return TEXT("Chasseur");
		case TEXT('B'): return TEXT("Bombardier");
		case TEXT('S'): return TEXT("Support");
		case TEXT('T'): return TEXT("Tank");
		default: return FString();
		}
	}

	/** Classe donnée par un vaisseau : sa première lettre reconnue (0 sans lettre). */
	inline TCHAR FromShip(const FIkkiItemDefinition& Ship)
	{
		for (const TCHAR Class : Ship.AircraftClasses)
		{
			if (IsValid(Class))
			{
				return Class;
			}
		}
		return 0;
	}

	/** Pour qui est un objet, en clair : « tous », « Tank », « Chasseur, Bombardier, Support ». */
	inline FString DescribeClasses(const FString& Classes)
	{
		if (Classes == TEXT("*"))
		{
			return TEXT("tous");
		}
		TArray<FString> Names;
		for (const TCHAR Class : Classes)
		{
			Names.Add(GetName(Class));
		}
		return FString::Join(Names, TEXT(", "));
	}
}
