#include "Skills/IkkiSkillTargetingComponent.h"

#include "Core/IkkiPlayerState.h"
#include "Flight/IkkiFlightComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Skills/IkkiSkillComponent.h"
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

UIkkiFlightComponent* UIkkiSkillTargetingComponent::GetFlight() const
{
	const APawn* Pawn = GetOwnPawn();
	return Pawn ? Pawn->FindComponentByClass<UIkkiFlightComponent>() : nullptr;
}

const AIkkiHUD* UIkkiSkillTargetingComponent::GetIkkiHud() const
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	return Controller ? Controller->GetHUD<AIkkiHUD>() : nullptr;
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
	if (!Skill->NeedsTargetChoice())
	{
		Skills->UseSkill(Skill->Id, GetOwnPawn());
		return;
	}
	if (bCanChoose)
	{
		if (!IsChoosing())
		{
			// Le pointeur part de là où la souris dirige l'avion.
			const UIkkiFlightComponent* Flight = GetFlight();
			Pointer = Flight ? Flight->GetSteerCursor() : FVector2D::ZeroVector;
		}
		PendingSkillId = Skill->Id;
		PendingSlot = Index;
		Caster = GetOwnPawn();
		SetComponentTickEnabled(true);
	}
}

void UIkkiSkillTargetingComponent::MovePointer(const FVector2D& MouseDelta, bool bPiloting)
{
	UIkkiFlightComponent* Flight = GetFlight();
	const AIkkiHUD* Hud = GetIkkiHud();
	if (!Flight || !Hud)
	{
		return;
	}
	if (bPiloting && Pointer.SizeSquared() <= 1.f)
	{
		Pointer = Flight->GetSteerCursor(); // Le vol a pu le recentrer (choc, volte-face).
	}
	const FVector2D Limit = Hud->GetPointerLimit();
	Pointer += MouseDelta * Flight->Settings.MouseSensitivity;
	Pointer.X = FMath::Clamp(Pointer.X, -Limit.X, Limit.X);
	Pointer.Y = FMath::Clamp(Pointer.Y, -Limit.Y, Limit.Y);
	if (bPiloting)
	{
		// Hors du grand cercle, l'avion tourne au maximum de ce côté.
		Flight->SetSteerCursor(Pointer);
	}
}

void UIkkiSkillTargetingComponent::ConfirmAtPointer()
{
	const AIkkiHUD* Hud = GetIkkiHud();
	const AIkkiPlayerState* Picked = Hud ? Hud->FindPlayerAt(Hud->SteerToScreen(Pointer)) : nullptr;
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
