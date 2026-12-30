#pragma once

#include "CoreMinimal.h"
#include "UI/Kit/IkkiUiStyle.h"

/** Une ligne chiffrée : nom à gauche, valeur à droite, puis un complément facultatif (écart, coefficient). */
struct FIkkiInfoLine
{
	FString Name;
	FString Value;
	FString Extra;
	FLinearColor ExtraColor = IkkiUiStyle::TextDim();
	/** Bonus de l'exemplaire, en vert juste après la valeur (« 150 +2 % »). Pas dans un tableau. */
	FString Bonus;
	/** Valeur une fois tout compté, entre la valeur et le bonus : « 120 (138) (+15 %) ». */
	FString Real;
	/** Couleur de Real et de Bonus. */
	FLinearColor BonusColor = IkkiUiStyle::Gain();
	FLinearColor ValueColor = IkkiUiStyle::Text();
	/** Un total : nom et valeur en couleur d'accent. */
	bool bTotal = false;
};

/** Une phrase en bas de la fiche (avertissement, geste possible). */
struct FIkkiInfoNote
{
	FString Text;
	FLinearColor Color = IkkiUiStyle::TextDim();
};

/** Une ligne de tableau : son nom, puis une case par colonne (seuls Value et Extra y servent). */
struct FIkkiInfoRow
{
	FString Name;
	TArray<FIkkiInfoLine> Cells;
};

/** Ce que montre la fiche au survol (SIkkiInfoCard) : objet, compétence, ou ce qui viendra. Une partie vide n'est pas affichée. */
struct FIkkiInfoCard
{
	/** Change quand la fiche doit être refaite alors qu'elle est ouverte (objet remplacé sous la souris). */
	FString Key;

	FString Title;
	FString Subtitle;
	FName IconName;
	FLinearColor IconColor = FLinearColor::White;
	FLinearColor IconPhotoTint = FLinearColor::White;
	FText IconLetters;

	/** Tableau facultatif, au-dessus des lignes : titres des colonnes, puis ses lignes. */
	TArray<FString> TableColumns;
	TArray<FIkkiInfoRow> TableRows;

	TArray<FIkkiInfoLine> Lines;
	/** Colonne de droite facultative : son titre, puis une addition par stat (total, puis d'où viennent les points). */
	FString SumsTitle;
	TArray<TArray<FIkkiInfoLine>> Sums;
	FString Description;
	TArray<FIkkiInfoNote> Notes;
};
