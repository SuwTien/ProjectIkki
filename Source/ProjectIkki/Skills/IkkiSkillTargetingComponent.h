#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiSkillTargetingComponent.generated.h"

class AIkkiHUD;
class APawn;
class UIkkiFlightComponent;
class UIkkiSkillComponent;
struct FIkkiSkillDefinition;

/**
 * Choix de la cible d'une compétence, sur le contrôleur du joueur (rien sur le serveur).
 * La touche d'une compétence sur soi ou sur toute la formation la lance tout de suite. Sinon le curseur du
 * vol devient vert et l'avion continue de le suivre : on clique sur une bulle de la formation
 * ou sur un avion à l'écran (le sien compris), ou on appuie sur la touche « sur soi »
 * (UIkkiInputSetup::SelfCast). La même touche une deuxième fois annule.
 * Le HUD dessine le curseur et dit quel joueur est dessous ; le serveur revérifie tout (UIkkiSkillComponent).
 */
UCLASS(ClassGroup = (Ikki))
class PROJECTIKKI_API UIkkiSkillTargetingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiSkillTargetingComponent();

	/** Touche de la barre (0..9). bCanChoose faux (une fenêtre est ouverte) : seulement les compétences sans cible à choisir. */
	void PressSlot(int32 Index, bool bCanChoose);

	/** Vrai pendant un choix si la souris ne pilote pas (tourelle, vue arrière, posé) : un pointeur à part, au lieu du curseur du vol. */
	bool HasOwnPointer() const;

	/** Souris : déplace ce pointeur à part. */
	void MovePointer(const FVector2D& MouseDelta, const FVector2D& Limit);

	/** Où l'on vise : curseur du vol ou pointeur à part, dans la même unité. */
	FVector2D GetPointer() const;

	/** Clic : lance sur le joueur sous le pointeur, ou annule s'il n'y a personne. */
	void ConfirmAtPointer();

	/** Touche « sur soi » : lance sur son propre avion. Sans choix en cours : rien. */
	void ConfirmSelf();

	void Cancel();

	bool IsChoosing() const { return !PendingSkillId.IsNone(); }

	/** Compétence en attente d'une cible, ou nullptr. */
	const FIkkiSkillDefinition* GetPendingSkill() const;

	/** Vrai si la compétence en attente peut viser cet avion. */
	bool CanPick(const APawn* Pawn) const;

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	APawn* GetOwnPawn() const;
	UIkkiSkillComponent* GetSkills() const;
	UIkkiFlightComponent* GetFlight() const;
	const AIkkiHUD* GetIkkiHud() const;
	void Launch(APawn* Target);

	FName PendingSkillId;
	int32 PendingSlot = INDEX_NONE;
	FVector2D Pointer = FVector2D::ZeroVector;
	/** Avion qui a commencé le choix : s'il change ou est abattu, on annule. */
	TWeakObjectPtr<APawn> Caster;
};
