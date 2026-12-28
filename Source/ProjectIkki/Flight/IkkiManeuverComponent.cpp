#include "Flight/IkkiManeuverComponent.h"

#include "Camera/IkkiCameraComponent.h"
#include "Data/IkkiSkillDefinition.h"
#include "Engine/World.h"
#include "Formation/IkkiFormationFlightComponent.h"
#include "GameFramework/Actor.h"

namespace
{
	/** Un rien de moins que 180 : la caméra, en retard, contourne alors toujours l'avion du même côté. */
	constexpr float ManeuverHalfTurnDegrees = 179.9f;
	constexpr float ManeuverCmPerMeter = 100.f;

	/** Part du recul déjà faite (0 à 1) : départ et arrêt en douceur. */
	float GetJumpShare(float Progress)
	{
		return 0.5f * (1.f - FMath::Cos(Progress * UE_PI));
	}
}

UIkkiManeuverComponent::UIkkiManeuverComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

bool UIkkiManeuverComponent::CanStart() const
{
	return Current == EManeuver::None && GetWorld()->GetTimeSeconds() - LastStartTime >= Settings.MinInterval;
}

void UIkkiManeuverComponent::Start(const FIkkiSkillDefinition& Skill)
{
	if (!Skill.IsManeuver() || !CanStart())
	{
		return;
	}
	LastStartTime = GetWorld()->GetTimeSeconds();
	Elapsed = 0.f;
	if (UIkkiFormationFlightComponent* Formation = GetOwner()->FindComponentByClass<UIkkiFormationFlightComponent>())
	{
		Formation->Stop();
	}
	if (Skill.Effect == EIkkiSkillEffect::BackJump)
	{
		Current = EManeuver::BackJump;
		Duration = Skill.Duration;
		JumpDistance = Skill.Power * ManeuverCmPerMeter;
		SetCameraTight(true);
	}
	else
	{
		Current = EManeuver::HalfTurn;
		Duration = Settings.HalfTurnDuration;
	}
}

void UIkkiManeuverComponent::StopManeuver()
{
	if (Current == EManeuver::BackJump)
	{
		SetCameraTight(false);
	}
	Current = EManeuver::None;
	TurnStep = 0.f;
	bJumpStep = false;
	BackSpeed = 0.f;
}

void UIkkiManeuverComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	TurnStep = 0.f;
	bJumpStep = false;
	BackSpeed = 0.f;
	if (Current == EManeuver::None || DeltaTime <= 0.f)
	{
		return;
	}

	// Différence entre deux avancements : le total est exact quel que soit le nombre d'images.
	const float SafeDuration = FMath::Max(Duration, KINDA_SMALL_NUMBER);
	const float Before = FMath::Min(1.f, Elapsed / SafeDuration);
	Elapsed += DeltaTime;
	const float After = FMath::Min(1.f, Elapsed / SafeDuration);

	if (Current == EManeuver::HalfTurn)
	{
		TurnStep = ManeuverHalfTurnDegrees * (After - Before);
	}
	else
	{
		bJumpStep = true;
		BackSpeed = JumpDistance * (GetJumpShare(After) - GetJumpShare(Before)) / DeltaTime;
	}

	if (After >= 1.f)
	{
		// Le vol lit encore le pas de cette image ; le suivant sera nul.
		if (Current == EManeuver::BackJump)
		{
			SetCameraTight(false);
		}
		Current = EManeuver::None;
	}
}

void UIkkiManeuverComponent::SetCameraTight(bool bTight) const
{
	if (UIkkiCameraComponent* Camera = GetOwner()->FindComponentByClass<UIkkiCameraComponent>())
	{
		Camera->SetTightFollow(bTight);
	}
}
