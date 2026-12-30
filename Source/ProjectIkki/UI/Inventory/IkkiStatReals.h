#pragma once

struct FIkkiInfoCard;
struct FIkkiStatSumInput;

/** Les valeurs réelles de la fiche au survol, une fois tout compté, buffs en cours compris : « 120 (138) (+15 %) ». Mêmes fonctions et même calcul qu'en vol. */
namespace IkkiStatReals
{
	/** Remplit Real et Bonus à côté de chaque stat déjà dans la fiche ; en rouge si l'avion y perd, rien si rien ne change. */
	void Fill(FIkkiInfoCard& Info, const FIkkiStatSumInput& Input);
}
