#include "Flight/IkkiRollComponent.h"

#include "Combat/IkkiTurretComponent.h"
#include "Core/IkkiNetLibrary.h"
#include "Engine/World.h"
#include "Flight/IkkiLandingComponent.h"
#include "Mastery/IkkiMasteryXpComponent.h"
#include "Skills/IkkiSkillComponent.h"

UIkkiRollComponent::UIkkiRollComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UIkkiRollComponent::NotifySideTap(float Direction)
{
	const float Now = GetWorld()->GetTimeSeconds();
	const bool bDoubleTap = Direction == LastTapDirection && (Now - LastTapTime) <= Settings.DoubleTapWindow;
	LastTapDirection = Direction;
	LastTapTime = Now;

	if (bDoubleTap && !UIkkiTurretComponent::IsTurretOn(GetOwner()) && !UIkkiSkillComponent::IsDomeOn(GetOwner()) && !UIkkiLandingComponent::IsLanding(GetOwner()) && (HasFreeRolls() || (!IsRolling() && CooldownLeft <= 0.f)))
	{
		if (IsRolling())
		{
			QueuedDirection = Direction;
		}
		else
		{
			StartRoll(Direction);
		}
		// Un troisième appui ne doit pas compter comme un nouveau double appui.
		LastTapDirection = 0.f;
	}
}

bool UIkkiRollComponent::HasFreeRolls() const
{
	const UIkkiSkillComponent* Skills = GetOwner()->FindComponentByClass<UIkkiSkillComponent>();
	return Skills && Skills->IsFreeRollOn();
}

void UIkkiRollComponent::StartRoll(float Direction)
{
	RollDirection = FMath::Sign(Direction);
	RollElapsed = 0.f;
	bDodgeCounted = false;
}

void UIkkiRollComponent::NotifyMissileDodged()
{
	UIkkiMasteryXpComponent* Mastery = GetOwner()->FindComponentByClass<UIkkiMasteryXpComponent>();
	if (Mastery && !bDodgeCounted && IkkiNet::IsLocallySimulated(GetOwner()))
	{
		bDodgeCounted = true;
		Mastery->ReportDodge();
	}
}

float UIkkiRollComponent::GetLateralSpeed() const
{
	if (!IsRolling())
	{
		return 0.f;
	}
	// Écart fort au début, qui retombe à la fin du tour.
	const float Progress = RollElapsed / FMath::Max(Settings.RollDuration, KINDA_SMALL_NUMBER);
	return RollDirection * Settings.RollLateralSpeed * FMath::Sin(Progress * UE_PI);
}

float UIkkiRollComponent::GetVisualRoll() const
{
	if (!IsRolling())
	{
		return 0.f;
	}
	const float Progress = RollElapsed / FMath::Max(Settings.RollDuration, KINDA_SMALL_NUMBER);
	return RollDirection * 360.f * Progress;
}

void UIkkiRollComponent::ResetRoll()
{
	RollDirection = 0.f;
	RollElapsed = 0.f;
	QueuedDirection = 0.f;
}

void UIkkiRollComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	CooldownLeft = CooldownLeft > 0.f && HasFreeRolls() ? 0.f : FMath::Max(0.f, CooldownLeft - DeltaTime);
	if (!IsRolling())
	{
		return;
	}

	RollElapsed += DeltaTime;
	if (RollElapsed >= Settings.RollDuration)
	{
		const float Next = QueuedDirection;
		ResetRoll();
		if (!HasFreeRolls())
		{
			CooldownLeft = Settings.Cooldown;
		}
		else if (Next != 0.f)
		{
			StartRoll(Next);
		}
	}
}
