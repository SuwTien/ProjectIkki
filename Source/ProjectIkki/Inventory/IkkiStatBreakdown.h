#pragma once

#include "CoreMinimal.h"

class UGameInstance;
struct FIkkiItemInstance;

/** Une stat et d'où elle vient : les quatre parts s'additionnent. */
struct FIkkiStatLine
{
	FString Name;
	/** Unité affichée (« % » ou vide). */
	FString Unit;
	/** L'avion seul (Fiches.csv). */
	float Ship = 0.f;
	/** Les points du pilote, dans cet avion. */
	float Pilot = 0.f;
	/** Les pièces montées, avec leurs préfixes, suffixes et enchantements. */
	float Parts = 0.f;
	/** Les buffs en cours. */
	float Buffs = 0.f;
	/** Plafond du total (FIkkiStatDefinition::Maximum) ; 0 = aucun. */
	float Maximum = 0.f;
	/** Signe à l'écran (FIkkiStatDefinition::ShownSign). */
	float ShownSign = 1.f;

	float GetTotal() const
	{
		const float Total = Ship + Pilot + Parts + Buffs;
		return Maximum > 0.f ? FMath::Min(Total, Maximum) : Total;
	}
};

/** Les huit stats d'un avion équipé, avec leur provenance, pour les fenêtres. Celles d'une arme, du moteur ou du radar sont dans leur fiche au survol (Ced). */
namespace IkkiStatBreakdown
{
	/**
	 * Equipped : une case par type, vaisseau compris (UIkkiInventory::GetEquippedItems). Toujours les mêmes lignes, dans le même
	 * ordre : deux équipements se comparent ligne à ligne.
	 */
	PROJECTIKKI_API TArray<FIkkiStatLine> Make(const UGameInstance& GameInstance, const TArray<FIkkiItemInstance>& Equipped);
}
