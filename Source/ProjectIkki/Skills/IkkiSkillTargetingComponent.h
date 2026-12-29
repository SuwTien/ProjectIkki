#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiSkillTargetingComponent.generated.h"

class APawn;
class UIkkiSkillComponent;
struct FIkkiSkillDefinition;

/**
 * Choix de la cible d'une compétence, sur le contrôleur du joueur (rien sur le serveur).
 * La touche d'une compétence sur soi ou sur toute la formation la lance tout de suite. Sinon la souris se libère :
 * on clique sur une bulle de la formation ou sur un joueur à l'écran, ou on appuie sur la touche « sur soi »
 * (UIkkiInputSetup::SelfCast). La même touche une deuxième fois annule.
 * Le HUD dit quel joueur est sous la souris ; le serveur revérifie tout (UIkkiSkillComponent).
 */
UCLASS(ClassGroup = (Ikki))
class PROJECTIKKI_API UIkkiSkillTargetingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiSkillTargetingComponent();

	/** Touche de la barre (0..9). bCanChoose faux (une fenêtre est ouverte) : seulement les compétences sans cible à choisir. */
	void PressSlot(int32 Index, bool bCanChoose);

	/** Clic : lance sur le joueur sous la souris, ou annule s'il n'y a personne. */
	void ConfirmAtMouse();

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
	void Launch(APawn* Target);

	FName PendingSkillId;
	int32 PendingSlot = INDEX_NONE;
	/** Avion qui a commencé le choix : s'il change ou est abattu, on annule. */
	TWeakObjectPtr<APawn> Caster;
};
