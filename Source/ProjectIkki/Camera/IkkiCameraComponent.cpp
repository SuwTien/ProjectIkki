#include "Camera/IkkiCameraComponent.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/SpringArmComponent.h"

UIkkiCameraComponent::UIkkiCameraComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UIkkiCameraComponent::BeginPlay()
{
	Super::BeginPlay();
	Arm = GetOwner()->FindComponentByClass<USpringArmComponent>();
	View = GetOwner()->FindComponentByClass<UCameraComponent>();
	LookBackDistance = Settings.LookBackArmLength;
	if (Arm.IsValid())
	{
		NormalArmLength = Arm->TargetArmLength;
		NormalHeight = Arm->SocketOffset.Z;
		NormalLocationLagSpeed = FMath::Max(Arm->CameraLagSpeed, 0.1f);
		CurrentLagInverse = 1.f / NormalLocationLagSpeed;
	}
}

void UIkkiCameraComponent::SetLookBackHeld(bool bHeld)
{
	bLookBackHeld = bHeld;
	if (USpringArmComponent* SpringArm = Arm.Get(); SpringArm && bHeld)
	{
		SpringArm->bEnableCameraRotationLag = false;
	}
	if (bHeld)
	{
		// Le bras tourné de 180° place la caméra devant l'avion, qui regarde derrière lui.
		// Passage très rapide (LookBackSpeed) ; le retour en vue normale est plus doux.
		TargetYaw = 180.f;
		TargetPitch = 0.f;
		return;
	}

	// Retour en vue normale par le chemin le plus court, même après plusieurs tours de souris.
	CurrentYaw = FRotator::NormalizeAxis(CurrentYaw);
	TargetYaw = 0.f;
	TargetPitch = 0.f;
}

void UIkkiCameraComponent::SetAimOffset(bool bActive, const FVector2D& Degrees)
{
	bAimOffset = bActive;
	if (!bLookBackHeld)
	{
		if (bActive)
		{
			// Par le plus court : la vue peut faire plusieurs tours sans revenir en arrière.
			TargetYaw += FMath::FindDeltaAngleDegrees(TargetYaw, static_cast<float>(Degrees.X));
		}
		else
		{
			CurrentYaw = FRotator::NormalizeAxis(CurrentYaw);
			TargetYaw = 0.f;
		}
		TargetPitch = bActive ? Degrees.Y : 0.f;
	}
}

void UIkkiCameraComponent::SetFreeView(bool bActive, const FRotator& WorldRotation)
{
	USpringArmComponent* SpringArm = Arm.Get();
	if (!SpringArm)
	{
		return;
	}
	FreeView = WorldRotation;
	if (bFreeView == bActive)
	{
		return;
	}
	bFreeView = bActive;
	if (bActive)
	{
		FreeViewStart = SpringArm->GetSocketRotation(USpringArmComponent::SocketName).Quaternion();
		FreeViewBlend = 0.f;
		return;
	}
	// On repart de la direction affichée. R encore maintenu : la vue arrière continue de là.
	const FRotator Relative = SpringArm->GetRelativeRotation().GetNormalized();
	CurrentYaw = Relative.Yaw;
	CurrentPitch = Relative.Pitch;
	TargetYaw = bLookBackHeld ? CurrentYaw : 0.f;
	TargetPitch = bLookBackHeld ? CurrentPitch : 0.f;
}

void UIkkiCameraComponent::SetGroundView(bool bActive)
{
	bGroundView = bActive;
	if (USpringArmComponent* SpringArm = Arm.Get())
	{
		SpringArm->bDoCollisionTest = bActive;
	}
}

FRotator UIkkiCameraComponent::GetViewRotation() const
{
	return Arm.IsValid() ? Arm->GetSocketRotation(USpringArmComponent::SocketName) : GetOwner()->GetActorRotation();
}

float UIkkiCameraComponent::GetViewHeight() const
{
	return Arm.IsValid() ? Arm->SocketOffset.Z + FVector::DotProduct(Arm->TargetOffset, GetViewRotation().Quaternion().GetUpVector()) : 0.f;
}

void UIkkiCameraComponent::AddZoomInput(float WheelDelta)
{
	if (!bLookBackHeld)
	{
		return;
	}
	LookBackDistance = FMath::Clamp(LookBackDistance - WheelDelta * Settings.ZoomStep, Settings.MinZoomDistance, Settings.MaxZoomDistance);
}

void UIkkiCameraComponent::AddOrbitInput(const FVector2D& MouseDelta)
{
	if (!bLookBackHeld)
	{
		return;
	}
	const float PitchSign = Settings.bInvertOrbitPitch ? 1.f : -1.f;
	TargetYaw += MouseDelta.X * Settings.OrbitSensitivity;
	TargetPitch = FMath::Clamp(TargetPitch + PitchSign * MouseDelta.Y * Settings.OrbitSensitivity, -Settings.MaxOrbitPitch, Settings.MaxOrbitPitch);
}

void UIkkiCameraComponent::UpdateTurnLook(float DeltaTime)
{
	const float LookSpeed = Settings.TurnLookSpeed / TurnHeaviness;
	TurnLookEased = FMath::Vector2DInterpTo(TurnLookEased, TurnLookTarget, DeltaTime, LookSpeed);
	TurnLook = FMath::Vector2DInterpTo(TurnLook, TurnLookEased, DeltaTime, LookSpeed);
	TurnLookYaw = FMath::FInterpTo(TurnLookYaw, static_cast<float>(TurnLook.X), DeltaTime, Settings.TurnLookYawSmoothSpeed / TurnHeaviness);
	if (UCameraComponent* Camera = View.Get())
	{
		// La caméra elle-même, pas le bras : le bras tournerait autour de l'avion, qui resterait figé au centre.
		Camera->SetRelativeRotation(FRotator(TurnLook.Y * Settings.TurnLookPitch, TurnLookYaw * Settings.TurnLookYaw, 0.f));
	}
	if (USpringArmComponent* SpringArm = Arm.Get())
	{
		SpringArm->SocketOffset.Z = NormalHeight - TurnLook.Y * Settings.TurnLookHeight;
	}
}

float UIkkiCameraComponent::GetFollowLength() const
{
	return NormalArmLength - CloseFollow;
}

void UIkkiCameraComponent::SetFlightSpeed(float Speed)
{
	const TArray<FVector2D>& Points = Settings.CloseFollowBySpeed;
	if (Points.IsEmpty())
	{
		CloseFollowTarget = 0.f;
		return;
	}
	CloseFollowTarget = static_cast<float>(Points.Last().Y);
	for (int32 Index = 1; Index < Points.Num(); ++Index)
	{
		const FVector2D& From = Points[Index - 1];
		const FVector2D& To = Points[Index];
		if (Speed < To.X)
		{
			CloseFollowTarget = static_cast<float>(FMath::GetMappedRangeValueClamped(FVector2D(From.X, To.X), FVector2D(From.Y, To.Y), static_cast<double>(Speed)));
			return;
		}
	}
}

void UIkkiCameraComponent::UpdateGroundLift(float DeltaTime)
{
	USpringArmComponent* SpringArm = Arm.Get();
	if (!SpringArm)
	{
		return;
	}
	GroundBlend = FMath::FInterpConstantTo(GroundBlend, bGroundView ? 1.f : 0.f, DeltaTime, 1.f / FMath::Max(Settings.GroundBlendTime, KINDA_SMALL_NUMBER));
	// Regarder vers le haut descend la caméra au bout du bras : on rend cette hauteur, mesurée dans l'axe de l'avion (il peut être en pente).
	const FVector Up = GetOwner()->GetActorUpVector();
	const float SinPitch = FMath::Clamp(static_cast<float>(FVector::DotProduct(GetViewRotation().Vector(), Up)), 0.f, 1.f);
	const float CosPitch = FMath::Sqrt(1.f - SinPitch * SinPitch);
	const float Lost = SpringArm->TargetArmLength * SinPitch + SpringArm->SocketOffset.Z * (1.f - CosPitch);
	SpringArm->TargetOffset = Up * FMath::SmoothStep(0.f, 1.f, GroundBlend) * (Settings.GroundExtraHeight + Lost);
}

void UIkkiCameraComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	CloseFollow = FMath::FInterpTo(CloseFollow, CloseFollowTarget, DeltaTime, Settings.CloseFollowSpeed);
	UpdateTurnLook(DeltaTime);
	UpdateGroundLift(DeltaTime);

	USpringArmComponent* SpringArm = Arm.Get();
	if (!SpringArm)
	{
		return;
	}

	if (bFreeView)
	{
		FreeViewBlend = FMath::Min(1.f, FreeViewBlend + DeltaTime / FMath::Max(Settings.FreeViewBlendTime, KINDA_SMALL_NUMBER));
		SpringArm->bEnableCameraRotationLag = false;
		SpringArm->SetWorldRotation(FQuat::Slerp(FreeViewStart, FreeView.Quaternion(), FMath::SmoothStep(0.f, 1.f, FreeViewBlend)));
		SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, GetFollowLength(), DeltaTime, Settings.TransitionSpeed);
		return;
	}

	const float Speed = bLookBackHeld ? Settings.LookBackSpeed : Settings.TransitionSpeed;
	CurrentYaw = FMath::FInterpTo(CurrentYaw, TargetYaw, DeltaTime, Speed);
	CurrentPitch = FMath::FInterpTo(CurrentPitch, TargetPitch, DeltaTime, Speed);
	SpringArm->SetRelativeRotation(FRotator(CurrentPitch, CurrentYaw, 0.f));

	const float TargetLength = bLookBackHeld ? LookBackDistance : GetFollowLength();
	SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, TargetLength, DeltaTime, Speed);

	// Retard de suivi : presque nul en vue arrière (la caméra tourne autour de l'avion) et en reculant,
	// normal en vue normale, avec un passage en douceur pour que la caméra ne recule pas d'un coup.
	const float TargetLagInverse = 1.f / (bLookBackHeld || bTightFollow || bReverseFollow ? FMath::Max(Settings.LookBackLocationLagSpeed, 0.1f) : NormalLocationLagSpeed);
	CurrentLagInverse = FMath::FInterpTo(CurrentLagInverse, TargetLagInverse, DeltaTime, Speed);
	SpringArm->CameraLagSpeed = 1.f / FMath::Max(CurrentLagInverse, KINDA_SMALL_NUMBER);

	// Le retard de rotation ralentirait la vue arrière : seulement en vue normale.
	const bool bNormalView = !bLookBackHeld && (bAimOffset || (FMath::Abs(CurrentYaw) < 1.f && FMath::Abs(CurrentPitch) < 1.f));
	SpringArm->bEnableCameraRotationLag = bNormalView;
	SpringArm->CameraRotationLagSpeed = Settings.FollowRotationLagSpeed;
}
