#include "Skills/IkkiSkillTargetingComponent.h"

#include "Camera/IkkiCameraComponent.h"
#include "Combat/IkkiTurretComponent.h"
#include "Core/IkkiPlayerState.h"
#include "Flight/IkkiFlightComponent.h"
#include "Flight/IkkiLandingComponent.h"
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
			// Le pointeur à part, s'il sert, part de là où la souris dirige l'avion.
			const UIkkiFlightComponent* Flight = GetFlight();
			Pointer = Flight ? Flight->GetSteerCursor() : FVector2D::ZeroVector;
		}
		PendingSkillId = Skill->Id;
		PendingSlot = Index;
		Caster = GetOwnPawn();
		SetComponentTickEnabled(true);
	}
}

bool UIkkiSkillTargetingComponent::HasOwnPointer() const
{
	const APawn* Pawn = GetOwnPawn();
	const UIkkiCameraComponent* Camera = Pawn ? Pawn->FindComponentByClass<UIkkiCameraComponent>() : nullptr;
	return IsChoosing() && ((Camera && Camera->IsLookBackHeld()) || UIkkiTurretComponent::IsTurretOn(Pawn) || UIkkiLandingComponent::IsLanding(Pawn));
}

void UIkkiSkillTargetingComponent::MovePointer(const FVector2D& MouseDelta, const FVector2D& Limit)
{
	if (const UIkkiFlightComponent* Flight = GetFlight())
	{
		Pointer = Flight->MoveCursor(Pointer, MouseDelta, Limit);
	}
}

FVector2D UIkkiSkillTargetingComponent::GetPointer() const
{
	const UIkkiFlightComponent* Flight = GetFlight();
	return Flight && !HasOwnPointer() ? Flight->GetSteerCursor() : Pointer;
}

void UIkkiSkillTargetingComponent::ConfirmAtPointer()
{
	const AIkkiHUD* Hud = GetIkkiHud();
	const AIkkiPlayerState* Picked = Hud ? Hud->FindPlayerAt(Hud->SteerToScreen(GetPointer())) : nullptr;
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
