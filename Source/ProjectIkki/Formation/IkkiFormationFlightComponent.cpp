#include "Formation/IkkiFormationFlightComponent.h"

#include "Combat/IkkiTurretComponent.h"
#include "Core/IkkiPlayerState.h"
#include "Flight/IkkiFlightComponent.h"
#include "Flight/IkkiLandingComponent.h"
#include "Formation/IkkiFormations.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Network/IkkiNetSyncComponent.h"
#include "Network/IkkiWarpComponent.h"
#include "Skills/IkkiSkillComponent.h"

namespace
{
	constexpr float FormationFlightMessageDuration = 3.f;
}

APawn* UIkkiFormationFlightComponent::FindLeaderPawn(FString& OutProblem) const
{
	const APawn* Own = Cast<APawn>(GetOwner());
	const AIkkiPlayerState* Player = Own ? Own->GetPlayerState<AIkkiPlayerState>() : nullptr;
	const AIkkiPlayerState* LeaderPlayer = IkkiFormations::GetFormationOf(Player).GetLeader();
	if (!LeaderPlayer)
	{
		OutProblem = TEXT("Vous n'avez pas de formation (F).");
		return nullptr;
	}
	if (LeaderPlayer == Player)
	{
		OutProblem = TEXT("Vous \u00EAtes le chef : ce sont les autres qui vous suivent.");
		return nullptr;
	}
	APawn* Pawn = LeaderPlayer->GetPawn();
	// Caché : abattu, il va réapparaître ailleurs.
	if (!Pawn || Pawn->IsHidden() || !Pawn->FindComponentByClass<UIkkiFlightComponent>())
	{
		OutProblem = TEXT("Le chef ne vole pas en ce moment.");
		return nullptr;
	}
	if (FVector::Dist(Pawn->GetActorLocation(), Own->GetActorLocation()) > Settings.MaxDistance)
	{
		OutProblem = FString::Printf(TEXT("Le chef est trop loin (plus de %d m)."), FMath::RoundToInt(Settings.MaxDistance / 100.f));
		return nullptr;
	}
	return Pawn;
}

FVector UIkkiFormationFlightComponent::GetSlotOffset() const
{
	const APawn* Own = Cast<APawn>(GetOwner());
	const AIkkiPlayerState* Player = Own ? Own->GetPlayerState<AIkkiPlayerState>() : nullptr;
	int32 Index = 1;
	const FIkkiFormation Formation = IkkiFormations::GetFormationOf(Player);
	for (int32 Position = 1; Position < Formation.Members.Num(); ++Position)
	{
		if (Formation.Members[Position] == Player)
		{
			Index = Position;
		}
	}
	const float Row = static_cast<float>((Index + 1) / 2);
	const float Side = Index % 2 == 1 ? 1.f : -1.f;
	return FVector(-Row * Settings.BackSpacing, Side * Row * Settings.SideSpacing, 0.f);
}

void UIkkiFormationFlightComponent::Toggle()
{
	if (bFollowing)
	{
		Stop();
		return;
	}
	if (UIkkiTurretComponent::IsTurretOn(GetOwner()))
	{
		Tell(TEXT("Quittez d'abord le mode tourelle."));
		return;
	}
	if (UIkkiSkillComponent::IsDomeOn(GetOwner()))
	{
		Tell(TEXT("Arr\u00EAtez d'abord la tourelle de d\u00E9fense."));
		return;
	}
	if (UIkkiLandingComponent::IsLanding(GetOwner()))
	{
		Tell(TEXT("D\u00E9collez d'abord (C)."));
		return;
	}
	FString Problem;
	APawn* Pawn = FindLeaderPawn(Problem);
	if (!Pawn)
	{
		Tell(Problem);
		return;
	}
	bFollowing = true;
	Alignment = 0.f;
	Leader = Pawn;
	LastLeaderLocation = Pawn->GetActorLocation();
	LastLeaderRotation = Pawn->GetActorQuat();
	LastTarget = LastLeaderLocation + Pawn->GetActorQuat().RotateVector(GetSlotOffset());
	SetLeaderSync(Pawn->FindComponentByClass<UIkkiNetSyncComponent>());
	Tell(TEXT("Accroch\u00E9 au chef."));
}

void UIkkiFormationFlightComponent::Stop()
{
	if (bFollowing)
	{
		bFollowing = false;
		Leader.Reset();
		SetLeaderSync(nullptr);
		Tell(TEXT("D\u00E9croch\u00E9 du chef."));
	}
}

bool UIkkiFormationFlightComponent::ComputeStep(float DeltaTime, FIkkiFormationStep& OutStep)
{
	if (!bFollowing)
	{
		return false;
	}
	FString Problem;
	const APawn* Pawn = FindLeaderPawn(Problem);
	// Chef changé, parti, abattu, ou réapparu ailleurs.
	if (!Pawn || Pawn != Leader.Get() || FVector::Dist(Pawn->GetActorLocation(), LastLeaderLocation) > Settings.LeaderJumpDistance)
	{
		Stop();
		return false;
	}

	const FQuat LeaderRotation = Pawn->GetActorQuat();
	const FVector Target = Pawn->GetActorLocation() + LeaderRotation.RotateVector(GetSlotOffset());

	// Volte-face du chef : sa place passe d'un coup de l'autre côté. On ne suit pas ce saut, on la rejoint.
	const float LeaderTurn = FMath::RadiansToDegrees(LeaderRotation.AngularDistance(LastLeaderRotation));
	if (LeaderTurn > Settings.LeaderFlipRate * DeltaTime)
	{
		LastTarget = Target;
		Alignment = 0.f;
	}

	// L'écart avec sa place se referme en douceur ; une fois refermé, on bouge exactement comme le chef.
	const FVector Gap = GetOwner()->GetActorLocation() - LastTarget;
	const FVector Closing = (FMath::VInterpTo(Gap, FVector::ZeroVector, DeltaTime, Settings.JoinInterpSpeed) - Gap)
		.GetClampedToMaxSize(Settings.JoinSpeed * DeltaTime);
	OutStep.Location = Target + Gap + Closing;

	Alignment = FMath::Min(1.f, Alignment + DeltaTime / FMath::Max(Settings.AlignTime, KINDA_SMALL_NUMBER));
	OutStep.Rotation = FQuat::Slerp(GetOwner()->GetActorQuat(), LeaderRotation, FMath::Square(Alignment));
	const UIkkiFlightComponent* LeaderFlight = Pawn->FindComponentByClass<UIkkiFlightComponent>();
	OutStep.Bank = LeaderFlight->GetVisualRoll();
	OutStep.Pitch = LeaderFlight->GetVisualPitch();
	OutStep.Yaw = LeaderFlight->GetVisualYaw();

	LastTarget = Target;
	LastLeaderLocation = Pawn->GetActorLocation();
	LastLeaderRotation = LeaderRotation;
	return true;
}

void UIkkiFormationFlightComponent::SetLeaderSync(UIkkiNetSyncComponent* NewSync)
{
	UIkkiFlightComponent* Flight = GetOwner()->FindComponentByClass<UIkkiFlightComponent>();
	if (!Flight)
	{
		return;
	}
	if (UIkkiNetSyncComponent* Old = LeaderSync.Get())
	{
		Flight->RemoveTickPrerequisiteComponent(Old);
	}
	LeaderSync = NewSync;
	if (NewSync)
	{
		Flight->AddTickPrerequisiteComponent(NewSync);
	}
}

void UIkkiFormationFlightComponent::Tell(const FString& Text) const
{
	UIkkiWarpComponent::ShowMessageTo(Cast<APawn>(GetOwner()), Text, FormationFlightMessageDuration);
}
