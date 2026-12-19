#include "Flight/IkkiFlightComponent.h"

#include "Components/SceneComponent.h"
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

void UIkkiFlightComponent::ResetState(const FVector& Location, float NewYaw)
{
	Yaw = NewYaw;
	Pitch = 0.f;
	Bank = 0.f;
	SteerCursor = FVector2D::ZeroVector;
	Speed = Settings.NormalSpeed;
	if (UIkkiStrafeComponent* StrafeComponent = Strafe.Get())
	{
		StrafeComponent->ResetStrafe();
	}

	GetOwner()->SetActorLocationAndRotation(Location, FRotator(0.f, Yaw, 0.f));
	if (USceneComponent* Visual = VisualRoot.Get())
	{
		Visual->SetRelativeRotation(FRotator::ZeroRotator);
	}
}

void UIkkiFlightComponent::BeginPlay()
{
	Super::BeginPlay();

	const FRotator Start = GetOwner()->GetActorRotation();
	Yaw = Start.Yaw;
	Pitch = Start.Pitch;
	Speed = Settings.NormalSpeed;
	Strafe = GetOwner()->FindComponentByClass<UIkkiStrafeComponent>();
	if (Strafe.IsValid())
	{
		// Le strafe calcule sa glissade avant que le vol ne déplace l'avion.
		AddTickPrerequisiteComponent(Strafe.Get());
	}
}

void UIkkiFlightComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdateSpeed(DeltaTime);
	UpdateRotation(DeltaTime);
	Move(DeltaTime);
}

float UIkkiFlightComponent::GetTargetSpeed() const
{
	switch (Throttle)
	{
	case EIkkiThrottle::Slow: return Settings.SlowSpeed;
	case EIkkiThrottle::Fast: return Settings.FastSpeed;
	default:                  return Settings.NormalSpeed;
	}
}

FVector2D UIkkiFlightComponent::GetEffectiveSteer() const
{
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
	Speed = FMath::FInterpConstantTo(Speed, GetTargetSpeed(), DeltaTime, Settings.Acceleration);
}

void UIkkiFlightComponent::UpdateRotation(float DeltaTime)
{
	const FVector2D Steer = GetEffectiveSteer();
	const float PitchSign = Settings.bInvertPitch ? -1.f : 1.f;

	Yaw = FRotator::NormalizeAxis(Yaw + Steer.X * Settings.MaxYawRate * DeltaTime);
	Pitch = FMath::Clamp(Pitch + PitchSign * Steer.Y * Settings.MaxPitchRate * DeltaTime,
		-Settings.MaxPitchAngle, Settings.MaxPitchAngle);
	const float StrafeBank = Strafe.IsValid() ? Strafe->GetBankOffset() : 0.f;
	const float TargetBank = FMath::Clamp(Steer.X * Settings.MaxBankAngle + StrafeBank, -Settings.MaxBankAngle, Settings.MaxBankAngle);
	Bank = FMath::FInterpTo(Bank, TargetBank, DeltaTime, Settings.BankInterpSpeed);

	GetOwner()->SetActorRotation(FRotator(Pitch, Yaw, 0.f));
	if (USceneComponent* Visual = VisualRoot.Get())
	{
		Visual->SetRelativeRotation(FRotator(0.f, 0.f, Bank));
	}
}

void UIkkiFlightComponent::Move(float DeltaTime)
{
	AActor* OwningActor = GetOwner();
	const float LateralSpeed = Strafe.IsValid() ? Strafe->GetLateralSpeed() : 0.f;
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

	// Contre le sol (surface plutôt horizontale) : le nez remonte et le curseur ne pique plus.
	if (Hit.Normal.Z > 0.5f)
	{
		Pitch = FMath::Max(Pitch, Settings.GroundBouncePitch);
		SteerCursor.Y = FMath::Max(SteerCursor.Y, 0.f);
		return;
	}

	// Contre un mur ou une colonne, pas trop en rasant : l'avion rebondit, son cap est réfléchi.
	if (Frontal > Settings.WallBounceMinFrontal)
	{
		FVector WallNormal = Hit.Normal;
		WallNormal.Z = 0.f;
		const FVector Bounced = GetOwner()->GetActorForwardVector().MirrorByVector(WallNormal.GetSafeNormal());
		Yaw = Bounced.Rotation().Yaw;
		SteerCursor.X = 0.f;
		GetOwner()->SetActorRotation(FRotator(Pitch, Yaw, 0.f));
	}
}
