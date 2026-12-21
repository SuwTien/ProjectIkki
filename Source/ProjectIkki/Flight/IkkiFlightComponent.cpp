#include "Flight/IkkiFlightComponent.h"

#include "Components/SceneComponent.h"
#include "Core/IkkiFlightMath.h"
#include "Core/IkkiNetLibrary.h"
#include "Flight/IkkiBoostComponent.h"
#include "Flight/IkkiGroundSkimComponent.h"
#include "Flight/IkkiHorizonComponent.h"
#include "Flight/IkkiRollComponent.h"
#include "Flight/IkkiStrafeComponent.h"
#include "GameFramework/Actor.h"

UIkkiFlightComponent::UIkkiFlightComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UIkkiFlightComponent::SetVisualRoot(USceneComponent* InVisualRoot)
{
	VisualRoot = InVisualRoot;
}

void UIkkiFlightComponent::AddSteerInput(const FVector2D& MouseDelta)
{
	SteerCursor += MouseDelta * Settings.MouseSensitivity;
	if (SteerCursor.SizeSquared() > 1.f)
	{
		SteerCursor.Normalize();
	}
}

void UIkkiFlightComponent::SetThrottle(EIkkiThrottle InThrottle)
{
	Throttle = InThrottle;
}

void UIkkiFlightComponent::SetSteerSuspended(bool bSuspended)
{
	bSteerSuspended = bSuspended;
}

void UIkkiFlightComponent::ResetState(const FVector& Location, float NewYaw)
{
	Orientation = FRotator(0.f, NewYaw, 0.f).Quaternion();
	Bank = 0.f;
	SteerCursor = FVector2D::ZeroVector;
	Speed = Settings.NormalSpeed;
	if (UIkkiStrafeComponent* StrafeComponent = Strafe.Get())
	{
		StrafeComponent->ResetStrafe();
	}
	if (UIkkiRollComponent* RollComponent = Roll.Get())
	{
		RollComponent->ResetRoll();
	}
	if (UIkkiBoostComponent* BoostComponent = Boost.Get())
	{
		BoostComponent->ResetBoost();
	}

	GetOwner()->SetActorLocationAndRotation(Location, Orientation);
	if (USceneComponent* Visual = VisualRoot.Get())
	{
		Visual->SetRelativeRotation(FRotator::ZeroRotator);
	}
}

void UIkkiFlightComponent::BeginPlay()
{
	Super::BeginPlay();

	Orientation = GetOwner()->GetActorQuat();
	Speed = Settings.NormalSpeed;
	Horizon = GetOwner()->FindComponentByClass<UIkkiHorizonComponent>();
	Strafe = GetOwner()->FindComponentByClass<UIkkiStrafeComponent>();
	Roll = GetOwner()->FindComponentByClass<UIkkiRollComponent>();
	Boost = GetOwner()->FindComponentByClass<UIkkiBoostComponent>();
	GroundSkim = GetOwner()->FindComponentByClass<UIkkiGroundSkimComponent>();

	// Ces composants se mettent à jour avant que le vol ne déplace l'avion.
	for (UActorComponent* Helper : TArray<UActorComponent*>{ Strafe.Get(), Roll.Get(), Boost.Get(), GroundSkim.Get() })
	{
		if (Helper)
		{
			AddTickPrerequisiteComponent(Helper);
		}
	}
}

void UIkkiFlightComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// L'avion d'un autre joueur ne vole pas ici : il suit les positions reçues (UIkkiNetSyncComponent).
	if (!IkkiNet::IsLocallySimulated(GetOwner()))
	{
		return;
	}

	UpdateSpeed(DeltaTime);
	UpdateRotation(DeltaTime);
	Move(DeltaTime);
}

float UIkkiFlightComponent::GetTargetSpeed() const
{
	float Target = Settings.NormalSpeed;
	if (Boost.IsValid() && Boost->IsBoosting())
	{
		Target = Boost->Settings.BoostSpeed;
	}
	else if (Throttle == EIkkiThrottle::Slow)
	{
		Target = Settings.SlowSpeed;
	}
	else if (Throttle == EIkkiThrottle::Fast)
	{
		Target = Settings.FastSpeed;
	}

	// Au ras du sol, la vitesse possible est plus haute.
	return Target + (GroundSkim.IsValid() ? GroundSkim->GetSpeedBonus() : 0.f);
}

float UIkkiFlightComponent::GetAcceleration() const
{
	return (Boost.IsValid() && Boost->IsBoosting()) ? Boost->Settings.BoostAcceleration : Settings.Acceleration;
}

FVector2D UIkkiFlightComponent::GetEffectiveSteer() const
{
	if (bSteerSuspended)
	{
		return FVector2D::ZeroVector;
	}

	// Zone morte appliquée sur chaque axe, puis remise à l'échelle 0..1.
	auto Shape = [this](float Value)
	{
		const float Magnitude = FMath::Max(0.f, (FMath::Abs(Value) - Settings.DeadZone) / (1.f - Settings.DeadZone));
		return FMath::Sign(Value) * Magnitude;
	};
	return FVector2D(Shape(SteerCursor.X), Shape(SteerCursor.Y));
}

void UIkkiFlightComponent::UpdateSpeed(float DeltaTime)
{
	Speed = FMath::FInterpConstantTo(Speed, GetTargetSpeed(), DeltaTime, GetAcceleration());
}

void UIkkiFlightComponent::UpdateRotation(float DeltaTime)
{
	const FVector2D Steer = GetEffectiveSteer();
	const float PitchSign = Settings.bInvertPitch ? -1.f : 1.f;

	// Tangage et lacet autour des axes de l'avion : le nez ne s'arrête jamais en haut.
	const FRotator LocalTurn(PitchSign * Steer.Y * Settings.MaxPitchRate * DeltaTime, Steer.X * Settings.MaxYawRate * DeltaTime, 0.f);
	Orientation = Orientation * LocalTurn.Quaternion();

	if (UIkkiHorizonComponent* HorizonComponent = Horizon.Get())
	{
		Orientation = IkkiFlightMath::RollAroundNose(Orientation, HorizonComponent->ComputeRollCorrection(Orientation, DeltaTime));
	}
	Orientation.Normalize();

	const float StrafeBank = Strafe.IsValid() ? Strafe->GetBankOffset() : 0.f;
	const float TargetBank = FMath::Clamp(Steer.X * Settings.MaxBankAngle + StrafeBank, -Settings.MaxBankAngle, Settings.MaxBankAngle);
	Bank = FMath::FInterpTo(Bank, TargetBank, DeltaTime, Settings.BankInterpSpeed);

	GetOwner()->SetActorRotation(Orientation);
	if (USceneComponent* Visual = VisualRoot.Get())
	{
		const float RollAngle = Roll.IsValid() ? Roll->GetVisualRoll() : 0.f;
		Visual->SetRelativeRotation(FRotator(0.f, 0.f, Bank + RollAngle));
	}
}

void UIkkiFlightComponent::Move(float DeltaTime)
{
	AActor* OwningActor = GetOwner();
	const float LateralSpeed = (Strafe.IsValid() ? Strafe->GetLateralSpeed() : 0.f)
		+ (Roll.IsValid() ? Roll->GetLateralSpeed() : 0.f);
	const FVector Velocity = OwningActor->GetActorForwardVector() * Speed + OwningActor->GetActorRightVector() * LateralSpeed;
	const FVector Delta = Velocity * DeltaTime;

	// Collision par sphère (comme l'ancien jeu : pas de collision au polygone près).
	// En cas de choc, l'avion glisse le long de l'obstacle au lieu de s'arrêter net.
	FHitResult Hit;
	OwningActor->AddActorWorldOffset(Delta, true, &Hit);
	if (!Hit.bBlockingHit)
	{
		return;
	}

	// Déjà enfoncé dans un obstacle : on ressort d'abord, sans test de collision.
	if (Hit.bStartPenetrating)
	{
		OwningActor->AddActorWorldOffset(Hit.Normal * (Hit.PenetrationDepth + 10.f), false);
		HandleImpact(Hit);
		return;
	}

	const FVector Remaining = Delta * (1.f - Hit.Time);
	OwningActor->AddActorWorldOffset(FVector::VectorPlaneProject(Remaining, Hit.Normal), true);
	HandleImpact(Hit);
}

void UIkkiFlightComponent::HandleImpact(const FHitResult& Hit)
{
	// Choc de face : grosse perte de vitesse. Frottement rasant : presque rien.
	const float Frontal = FMath::Abs(FVector::DotProduct(GetOwner()->GetActorForwardVector(), Hit.Normal));
	Speed *= FMath::Lerp(1.f, Settings.ImpactSpeedFactor, Frontal);

	if (UIkkiStrafeComponent* StrafeComponent = Strafe.Get())
	{
		StrafeComponent->ResetStrafe();
	}

	// Contre le sol (surface plutôt horizontale) : à plat, le nez remonte et le curseur ne pique plus.
	if (Hit.Normal.Z > 0.5f)
	{
		const FRotator Current = Orientation.Rotator();
		Orientation = FRotator(FMath::Max(Current.Pitch, Settings.GroundBouncePitch), Current.Yaw, 0.f).Quaternion();
		SteerCursor.Y = FMath::Max(SteerCursor.Y, 0.f);
		GetOwner()->SetActorRotation(Orientation);
		return;
	}

	// Contre le plafond de la zone : le nez redescend.
	if (Hit.Normal.Z < -0.5f)
	{
		const FRotator Current = Orientation.Rotator();
		Orientation = FRotator(FMath::Min(Current.Pitch, -Settings.GroundBouncePitch), Current.Yaw, Current.Roll).Quaternion();
		SteerCursor.Y = FMath::Min(SteerCursor.Y, 0.f);
		GetOwner()->SetActorRotation(Orientation);
		return;
	}

	// Contre un mur ou une colonne, pas trop en rasant : l'avion rebondit, son cap est réfléchi.
	if (Frontal > Settings.WallBounceMinFrontal)
	{
		FVector WallNormal = Hit.Normal;
		WallNormal.Z = 0.f;
		const FVector Bounced = Orientation.GetForwardVector().MirrorByVector(WallNormal.GetSafeNormal());
		Orientation = FRotationMatrix::MakeFromXZ(Bounced, Orientation.GetUpVector()).ToQuat();
		SteerCursor.X = 0.f;
		GetOwner()->SetActorRotation(Orientation);
	}
}
