#pragma once

#include "CoreMinimal.h"
#include "InputActionValue.h"
#include "UObject/Object.h"
#include "IkkiInputSetup.generated.h"

class UInputAction;
class UInputMappingContext;

/**
 * Crée dans le code toutes les actions Enhanced Input et leurs touches (clavier AZERTY, ZQSD).
 * Seul endroit où l'on associe une touche à une action : ajouter les futures touches ici.
 */
UCLASS()
class PROJECTIKKI_API UIkkiInputSetup : public UObject
{
	GENERATED_BODY()

public:
	void Build();

	/** Pour l'onglet « Touches » : (ce que fait la touche, nom de la touche), dans l'ordre. */
	static void GetKeyHelp(TArray<TPair<FText, FText>>& OutRows);

	UPROPERTY()
	TObjectPtr<UInputMappingContext> Context;

	/** Souris : direction de l'avion (2D). */
	UPROPERTY()
	TObjectPtr<UInputAction> Steer;

	/** Z maintenu : vitesse rapide. */
	UPROPERTY()
	TObjectPtr<UInputAction> Fast;

	/** S maintenu : vitesse lente. */
	UPROPERTY()
	TObjectPtr<UInputAction> Slow;

	/** Q maintenu : strafe à gauche ; double appui = tonneau. */
	UPROPERTY()
	TObjectPtr<UInputAction> StrafeLeft;

	/** D maintenu : strafe à droite ; double appui = tonneau. */
	UPROPERTY()
	TObjectPtr<UInputAction> StrafeRight;

	/** Espace maintenu : boost. */
	UPROPERTY()
	TObjectPtr<UInputAction> Boost;

	/** C : se poser, décoller. */
	UPROPERTY()
	TObjectPtr<UInputAction> Land;

	/** X : horizon automatique / mode libre. */
	UPROPERTY()
	TObjectPtr<UInputAction> ToggleHorizon;

	/** R maintenu : vue arrière, caméra à la souris, avion tout droit, remise à plat en mode libre. */
	UPROPERTY()
	TObjectPtr<UInputAction> Relevel;

	/** Molette : zoom de la caméra pendant la vue arrière (R maintenu). */
	UPROPERTY()
	TObjectPtr<UInputAction> Zoom;

	/** Maj : cibler l'ennemi du cercle de visée (ou changer, ou annuler). */
	UPROPERTY()
	TObjectPtr<UInputAction> Lock;

	/** Clic gauche maintenu : canon. */
	UPROPERTY()
	TObjectPtr<UInputAction> Fire;

	/** Clic droit : missile. */
	UPROPERTY()
	TObjectPtr<UInputAction> Missile;

	/** I : ouvrir ou fermer l'inventaire. */
	UPROPERTY()
	TObjectPtr<UInputAction> Inventory;

	/** K : ouvrir ou fermer la fenêtre des compétences. */
	UPROPERTY()
	TObjectPtr<UInputAction> SkillWindow;

	/** F : ouvrir ou fermer la fenêtre Formation. */
	UPROPERTY()
	TObjectPtr<UInputAction> Formation;

	/** G : s'accrocher au chef de la formation, ou se décrocher. */
	UPROPERTY()
	TObjectPtr<UInputAction> FormationFlight;

	/** E : ouvrir la boutique visée, en ville ; fermer la fenêtre ouverte. */
	UPROPERTY()
	TObjectPtr<UInputAction> Interact;

	/** Touches 1 à 9 puis 0 : les dix cases de la barre de compétences (index 0..9). */
	UPROPERTY()
	TArray<TObjectPtr<UInputAction>> SkillSlots;

	/** Touche à gauche du 1 : la compétence qui attend une cible part sur soi. Secrète : absente de l'onglet « Touches » (Ced). */
	UPROPERTY()
	TObjectPtr<UInputAction> SelfCast;

	/** Échap : menu (Reprendre, Accueil, Quitter le jeu), ou ferme la fenêtre ouverte. */
	UPROPERTY()
	TObjectPtr<UInputAction> Menu;

private:
	UInputAction* MakeAction(const TCHAR* Name, EInputActionValueType ValueType);
};
