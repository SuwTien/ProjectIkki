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

/** Un objet du jeu, tel que décrit par une ligne d'une liste de Content/Data/Objets/ (une liste par type). */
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
};
