#include "Skills/IkkiSkillTargetingComponent.h"

#include "Core/IkkiPlayerState.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Skills/IkkiSkillComponent.h"
#include "UI/IkkiGameWindow.h"
#include "UI/IkkiHUD.h"

UIkkiSkillTargetingComponent::UIkkiSkillTargetingComponent()
{
	// Le tick ne sert que pendant un choix.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

APawn* UIkkiSkillTargetingComponent::GetOwnPawn() const
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	return Controller ? Controller->GetPawn() : nullptr;
}

UIkkiSkillComponent* UIkkiSkillTargetingComponent::GetSkills() const
{
	const APawn* Pawn = GetOwnPawn();
	return Pawn ? Pawn->FindComponentByClass<UIkkiSkillComponent>() : nullptr;
}

const FIkkiSkillDefinition* UIkkiSkillTargetingComponent::GetPendingSkill() const
{
	const UIkkiSkillComponent* Skills = GetSkills();
	return Skills && IsChoosing() ? Skills->FindOwnedSkill(PendingSkillId) : nullptr;
}

bool UIkkiSkillTargetingComponent::CanPick(const APawn* Pawn) const
{
	const FIkkiSkillDefinition* Skill = GetPendingSkill();
	const APawn* Own = GetOwnPawn();
	return Skill && Own && Pawn && UIkkiSkillComponent::CanTarget(*Own, *Pawn, Skill->Target);
}

void UIkkiSkillTargetingComponent::PressSlot(int32 Index, bool bCanChoose)
{
	UIkkiSkillComponent* Skills = GetSkills();
	const FIkkiSkillDefinition* Skill = Skills ? Skills->FindReadySlotSkill(Index) : nullptr;
	if (!Skill)
	{
		return;
	}
	if (IsChoosing() && PendingSlot == Index)
	{
		Cancel(); // Deuxième appui : on renonce.
		return;
	}
	if (Skill->Target == EIkkiSkillTarget::Self)
	{
		Skills->UseSkill(Skill->Id, GetOwnPawn());
		return;
	}
	if (bCanChoose)
	{
		PendingSkillId = Skill->Id;
		PendingSlot = Index;
		Caster = GetOwnPawn();
		UIkkiGameWindow::FreeMouse(Cast<APlayerController>(GetOwner()), true);
		SetComponentTickEnabled(true);
	}
}

void UIkkiSkillTargetingComponent::ConfirmAtMouse()
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	const AIkkiHUD* Hud = Controller ? Controller->GetHUD<AIkkiHUD>() : nullptr;
	FVector2D Mouse;
	const AIkkiPlayerState* Picked = Hud && Controller->GetMousePosition(Mouse.X, Mouse.Y) ? Hud->FindPlayerAt(Mouse) : nullptr;
	if (Picked && CanPick(Picked->GetPawn()))
	{
		Launch(Picked->GetPawn());
	}
	else
	{
		Cancel();
	}
}

void UIkkiSkillTargetingComponent::ConfirmSelf()
{
	if (IsChoosing())
	{
		Launch(GetOwnPawn());
	}
}

void UIkkiSkillTargetingComponent::Launch(APawn* Target)
{
	const FName SkillId = PendingSkillId;
	UIkkiSkillComponent* Skills = GetSkills();
	Cancel();
	if (Skills)
	{
		Skills->UseSkill(SkillId, Target);
	}
}

void UIkkiSkillTargetingComponent::Cancel()
{
	if (IsChoosing())
	{
		PendingSkillId = NAME_None;
		PendingSlot = INDEX_NONE;
		SetComponentTickEnabled(false);
		UIkkiGameWindow::FreeMouse(Cast<APlayerController>(GetOwner()), false);
	}
}

void UIkkiSkillTargetingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const APawn* Pawn = GetOwnPawn();
	if (!Pawn || Pawn != Caster.Get() || Pawn->IsHidden())
	{
		Cancel();
	}
}
