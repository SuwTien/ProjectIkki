#pragma once

#include "CoreMinimal.h"

class UStaticMesh;

/** Sortie d'un réacteur : une ligne de Data/Reacteurs.csv. En cm, dans le repère du modèle (nez vers +X). */
struct FIkkiEngineNozzle
{
	FVector Location = FVector::ZeroVector;
	float Width = 0.f;
	float Height = 0.f;
	FLinearColor Color = FLinearColor::White;
};

/** Modèle 3D d'un avion : une ligne de Data/Avions.csv. Le modèle a le nez vers +X et l'origine au centre. */
struct FIkkiHullDefinition
{
	/** Nom de l'avion, écrit dans la colonne Avion des vaisseaux (Data/Objets/Vaisseaux.csv). */
	FName Id;
	TSoftObjectPtr<UStaticMesh> Mesh;

	/** Plus grande dimension horizontale voulue en jeu, en cm. */
	float Length = 0.f;

	/** Réacteurs, d'où partent les flammes (UIkkiEngineFlameComponent). */
	TArray<FIkkiEngineNozzle> Nozzles;
};
