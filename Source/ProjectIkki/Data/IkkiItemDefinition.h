#pragma once

#include "CoreMinimal.h"
#include "Algo/AnyOf.h"
#include "Data/IkkiEngineStats.h"
#include "Data/IkkiRadarStats.h"
#include "Data/IkkiWeaponStats.h"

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

/** Vrai si une liste de classes (« T », « CBS » ou * pour toutes) contient une des classes du vaisseau (deux pour un hybride). Objets et compétences. */
inline bool IkkiClassListFits(const FString& Classes, const FString& ShipClasses)
{
	int32 Unused;
	return Classes == TEXT("*") || Algo::AnyOf(ShipClasses, [&Classes, &Unused](TCHAR Class) { return Classes.FindChar(Class, Unused); });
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

	/** Vaisseaux : teinte du modèle 3D et de sa photo (colonne Teinte) ; blanc = couleurs d'origine. */
	FLinearColor Tint = FLinearColor::White;

	/** Canons et missiles : le reste de leurs stats (les dégâts sont dans Value). */
	FIkkiWeaponStats Weapon;
	/** Moteurs : le reste de leurs stats (la vitesse normale est dans Value). */
	FIkkiEngineStats Engine;
	/** Électronique : portées du radar. */
	FIkkiRadarStats Radar;

	/** Vrai si un avion de ces classes (deux pour un hybride) peut monter l'objet. */
	bool FitsClass(const FString& ShipClasses) const { return IkkiClassListFits(AircraftClasses, ShipClasses); }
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

	/** Classes données par un vaisseau : une lettre, ou deux pour un hybride, toujours dans l'ordre de All (vide sans lettre). */
	inline FString FromShip(const FIkkiItemDefinition& Ship)
	{
		FString Classes;
		for (const TCHAR Class : All)
		{
			int32 Unused;
			if (Ship.AircraftClasses.FindChar(Class, Unused))
			{
				Classes.AppendChar(Class);
			}
		}
		return Classes;
	}

	/** Nom des classes d'un vaisseau : « Chasseur », « Chasseur-Support » pour un hybride. */
	inline FString GetShipName(const FString& Classes)
	{
		TArray<FString> Names;
		for (const TCHAR Class : Classes)
		{
			Names.Add(GetName(Class));
		}
		return FString::Join(Names, TEXT("-"));
	}

	/** Pour qui est un objet, en clair : « Tank », « Chasseur, Support ». Toujours les noms, même si l'objet va à tous (« * »). */
	inline FString DescribeClasses(const FString& Classes)
	{
		TArray<FString> Names;
		for (const TCHAR Class : All)
		{
			int32 Unused;
			if (Classes == TEXT("*") || Classes.FindChar(Class, Unused))
			{
				Names.Add(GetName(Class));
			}
		}
		return FString::Join(Names, TEXT(", "));
	}
}
