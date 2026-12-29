#include "Combat/IkkiTurretComponent.h"

#include "Camera/IkkiCameraComponent.h"
#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiCannonComponent.h"
#include "Combat/IkkiTargetableComponent.h"
#include "Core/IkkiNetLibrary.h"
#include "Core/IkkiPlayerState.h"
#include "Engine/World.h"
#include "Flight/IkkiFlightComponent.h"
#include "Formation/IkkiFormationFlightComponent.h"
#include "Formation/IkkiFormations.h"
#include "GameFramework/Pawn.h"
#include "Skills/IkkiSkillComponent.h"

UIkkiTurretComponent::UIkkiTurretComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UIkkiTurretComponent::BeginPlay()
{
	Super::BeginPlay();
	Skills = GetOwner()->FindComponentByClass<UIkkiSkillComponent>();
	Aim = GetOwner()->FindComponentByClass<UIkkiAimComponent>();
	Camera = GetOwner()->FindComponentByClass<UIkkiCameraComponent>();

	// Dans l'ordre : la tourelle vise, le vol tourne le vaisseau, puis la caméra (attachée au vaisseau) et le canon s'en servent.
	UIkkiFlightComponent* Flight = GetOwner()->FindComponentByClass<UIkkiFlightComponent>();
	if (!Flight)
	{
		return;
	}
	Flight->AddTickPrerequisiteComponent(this);
	for (UActorComponent* User : TArray<UActorComponent*>{ Camera.Get(), GetOwner()->FindComponentByClass<UIkkiCannonComponent>() })
	{
		if (User)
		{
			User->AddTickPrerequisiteComponent(Flight);
		}
	}
}

bool UIkkiTurretComponent::IsDeployed() const
{
	return Skills.IsValid() && Skills->FindActiveTurret() != nullptr;
}

bool UIkkiTurretComponent::IsTurretOn(const AActor* Actor)
{
	const UIkkiTurretComponent* Turret = Actor ? Actor->FindComponentByClass<UIkkiTurretComponent>() : nullptr;
	return Turret && Turret->IsDeployed();
}

bool UIkkiTurretComponent::IsNoseOnView() const
{
	return FVector::DotProduct(Nose.Vector(), View.Vector()) >= FMath::Cos(FMath::DegreesToRadians(Settings.AlignAngle));
}

void UIkkiTurretComponent::AddAimInput(const FVector2D& MouseDelta)
{
	const FVector2D Degrees = MouseDelta * Settings.MouseSensitivity;
	if (Tracked.IsValid())
	{
		Effort += Degrees; // Contre l'accrochage : voir UpdateView.
		return;
	}
	BaseView = ClampAim(BaseView + FRotator(Degrees.Y, Degrees.X, 0.f));
}

void UIkkiTurretComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!IkkiNet::IsLocallySimulated(GetOwner()))
	{
		return;
	}

	const bool bActive = IsDeployed();
	if (bActive != bWasActive)
	{
		bWasActive = bActive;
		if (bActive)
		{
			Enter();
		}
		else
		{
			Leave();
		}
	}
	if (!bActive)
	{
		return;
	}

	UpdateTarget();
	UpdateView(DeltaTime);
	Nose = TurnTowards(Nose, View, DeltaTime);
	if (Camera.IsValid())
	{
		Camera->SetFreeView(true, View);
	}
}

void UIkkiTurretComponent::Enter()
{
	// La vue ne bouge pas, même tournée avec R ; c'est le vaisseau qui vient s'aligner dessus (Ced).
	Nose = GetOwner()->GetActorRotation();
	Nose.Roll = 0.f;
	BaseView = ClampAim(Camera.IsValid() ? Camera->GetViewRotation() : Nose);
	View = BaseView;
	Effort = FVector2D::ZeroVector;
	Tracked.Reset();
	Released.Reset();

	// Une cible déjà verrouillée loin du viseur détournerait la vue : on la lâche.
	if (Aim.IsValid() && !Aim->IsLockedTargetInAimWithin(Aim->Settings.GetLockRange(), Settings.CatchAngle))
	{
		Aim->SetLockedTarget(nullptr);
	}
	if (UIkkiFormationFlightComponent* Formation = GetOwner()->FindComponentByClass<UIkkiFormationFlightComponent>())
	{
		Formation->Stop();
	}
}

void UIkkiTurretComponent::Leave()
{
	Tracked.Reset();
	if (Camera.IsValid())
	{
		Camera->SetFreeView(false, View);
	}
}

bool UIkkiTurretComponent::CanCatch(const AActor& Target) const
{
	if (&Target == Released.Get() && GetWorld()->GetTimeSeconds() < ReleasedUntil)
	{
		return false;
	}
	// Jamais un membre de sa formation.
	const APawn* Own = Cast<APawn>(GetOwner());
	const APawn* Other = Cast<APawn>(&Target);
	return !Own || !Other || !IkkiFormations::AreTogether(Own->GetPlayerState<AIkkiPlayerState>(), Other->GetPlayerState<AIkkiPlayerState>());
}

void UIkkiTurretComponent::UpdateTarget()
{
	UIkkiAimComponent* AimComponent = Aim.Get();
	if (!AimComponent)
	{
		return;
	}
	if (!AimComponent->GetLockedTarget())
	{
		AimComponent->SetLockedTarget(AimComponent->FindClosestToCenter(Settings.CatchAngle, AimComponent->Settings.CannonRange,
			[this](const AActor& Target) { return CanCatch(Target); }));
	}
	// Accrochée toute seule, choisie avec Maj, perdue ou abattue : dans tous les cas la vue repart d'où elle est.
	if (AimComponent->GetLockedTarget() != Tracked.Get())
	{
		Tracked = AimComponent->GetLockedTarget();
		BaseView = View;
		Effort = FVector2D::ZeroVector;
	}
}

void UIkkiTurretComponent::UpdateView(float DeltaTime)
{
	const UIkkiTargetableComponent* Target = Tracked.Get();
	if (!Target)
	{
		// Cible disparue pendant qu'on forçait : la vue garde l'écart, sans sursaut.
		BaseView = ClampAim(BaseView + FRotator(Effort.Y, Effort.X, 0.f));
		Effort = FVector2D::ZeroVector;
		View = BaseView;
		return;
	}

	BaseView = TurnTowards(BaseView, GetViewTo(*Target), DeltaTime);
	View = ClampAim(BaseView + FRotator(Effort.Y, Effort.X, 0.f));
	if (Effort.Size() > Settings.BreakAngle)
	{
		Released = Target->GetOwner();
		ReleasedUntil = GetWorld()->GetTimeSeconds() + Settings.ReleaseDelay;
		Tracked.Reset();
		if (Aim.IsValid())
		{
			Aim->SetLockedTarget(nullptr);
		}
		BaseView = View;
		Effort = FVector2D::ZeroVector;
		return;
	}
	Effort = FMath::Vector2DInterpTo(Effort, FVector2D::ZeroVector, DeltaTime, Settings.EffortRecovery);
}

FRotator UIkkiTurretComponent::GetViewTo(const UIkkiTargetableComponent& Target) const
{
	const FVector ToTarget = Target.GetTargetLocation() - GetOwner()->GetActorLocation();
	FRotator Direction = ToTarget.Rotation();
	// La caméra est plus haute que l'avion : on baisse la vue juste assez pour que la cible soit au centre de l'écran.
	const float Height = Camera.IsValid() ? Camera->GetViewHeight() : 0.f;
	const float Ratio = FMath::Clamp(Height / FMath::Max(1.f, static_cast<float>(ToTarget.Size())), -1.f, 1.f);
	Direction.Pitch -= FMath::RadiansToDegrees(FMath::Asin(Ratio));
	return ClampAim(Direction);
}

FRotator UIkkiTurretComponent::TurnTowards(const FRotator& From, const FRotator& To, float DeltaTime) const
{
	const float MaxStep = Settings.TurnRate * DeltaTime;
	const float YawStep = FMath::Clamp(FMath::FindDeltaAngleDegrees(static_cast<float>(From.Yaw), static_cast<float>(To.Yaw)), -MaxStep, MaxStep);
	const float PitchStep = FMath::Clamp(static_cast<float>(To.Pitch - From.Pitch), -MaxStep, MaxStep);
	// Sans limiter l'angle : en partant d'un piqué plus raide que la limite, le vaisseau y revient sans saut.
	return FRotator(From.Pitch + PitchStep, FRotator::NormalizeAxis(From.Yaw + YawStep), 0.f);
}

FRotator UIkkiTurretComponent::ClampAim(const FRotator& Rotation) const
{
	return FRotator(FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch), Settings.MinPitch, Settings.MaxPitch), FRotator::NormalizeAxis(Rotation.Yaw), 0.f);
}
