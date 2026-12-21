#pragma once

#include "CoreMinimal.h"

/** Type d'emplacement d'un objet : où il se monte sur l'avion. */
enum class EIkkiItemType : uint8
{
	Cannon,
	Missile,
	Engine,
	Armor,
	Electronics,
	Count
};

/** Un objet du jeu, tel que décrit par une ligne d'une liste de Data/Objets/ (une liste par type). */
struct FIkkiItemDefinition
{
	FName Id;
	FString Name;
	/** Classe d'avion à qui l'objet est destiné : C, B, S, T, ou * pour tous. */
	TCHAR AircraftClass = TEXT('*');
	EIkkiItemType Type = EIkkiItemType::Cannon;
	/** Niveau de l'objet (1 = de base). */
	int32 Level = 1;
	/** Valeur principale (dégâts, vitesse, protection...), selon le type. */
	float Value = 0.f;
	int32 Price = 0;
	/** Couleur de l'icône provisoire. */
	FLinearColor Color = FLinearColor::White;
	FString Description;

	/** Vrai si un avion de cette classe peut monter l'objet. */
	bool FitsClass(TCHAR Class) const { return AircraftClass == TEXT('*') || AircraftClass == Class; }
};

/** Classes d'avions : C chasseur, B bombardier, S support, T tank (CONCEPTION.md section 4). */
namespace IkkiAircraftClass
{
	inline constexpr TCHAR All[] = { TEXT('C'), TEXT('B'), TEXT('S'), TEXT('T') };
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
}
