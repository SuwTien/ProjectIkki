#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiPlaceMemory.generated.h"

class APawn;
class APlayerController;
class UIkkiPlaceSave;

/**
 * Reprise de la partie là où on l'a quittée : retient la zone, la position et le cap du personnage choisi
 * (une sauvegarde par personnage), et y replace l'avion ou le personnage au retour (Solo ou Héberger).
 * Le point de départ de la zone ne change pas : c'est toujours là qu'un avion abattu réapparaît.
 */
UCLASS()
class PROJECTIKKI_API UIkkiPlaceMemory : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Note où est le joueur de cette machine (rien si son avion est abattu ou s'il n'a pas de pion). */
	void Remember(const APlayerController* Controller) const;

	/** Accueil, juste avant d'ouvrir la partie : zone où reprendre (la ville sans sauvegarde). La reprise sert une seule fois. */
	int32 PrepareResume();

	/** Game Mode, une fois la zone construite et le joueur en place : le remet où il était, si la partie vient d'être reprise. */
	void Resume(APlayerController* Controller);

private:
	/** Faux si la place n'existe plus (décor changé depuis) : on reste au départ. */
	static bool PlacePawn(APawn* Pawn, const UIkkiPlaceSave& Place);

	bool bResumePending = false;
};
