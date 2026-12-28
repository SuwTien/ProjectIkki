#include "Camera/IkkiCameraComponent.h"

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
	LookBackDistance = Settings.LookBackArmLength;
	if (Arm.IsValid())
	{
		NormalArmLength = Arm->TargetArmLength;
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
		TargetYaw = bActive ? Degrees.X : 0.f;
		TargetPitch = bActive ? Degrees.Y : 0.f;
	}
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

void UIkkiCameraComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	USpringArmComponent* SpringArm = Arm.Get();
	if (!SpringArm)
	{
		return;
	}

	const float Speed = bLookBackHeld ? Settings.LookBackSpeed : Settings.TransitionSpeed;
	CurrentYaw = FMath::FInterpTo(CurrentYaw, TargetYaw, DeltaTime, Speed);
	CurrentPitch = FMath::FInterpTo(CurrentPitch, TargetPitch, DeltaTime, Speed);
	SpringArm->SetRelativeRotation(FRotator(CurrentPitch, CurrentYaw, 0.f));

	const float TargetLength = bLookBackHeld ? LookBackDistance : NormalArmLength;
	SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, TargetLength, DeltaTime, Speed);

	// Retard de suivi : presque nul en vue arrière (la caméra tourne autour de l'avion) et en saut arrière,
	// normal en vue normale, avec un passage en douceur pour que la caméra ne recule pas d'un coup.
	const float TargetLagInverse = 1.f / (bLookBackHeld || bTightFollow ? FMath::Max(Settings.LookBackLocationLagSpeed, 0.1f) : NormalLocationLagSpeed);
	CurrentLagInverse = FMath::FInterpTo(CurrentLagInverse, TargetLagInverse, DeltaTime, Speed);
	SpringArm->CameraLagSpeed = 1.f / FMath::Max(CurrentLagInverse, KINDA_SMALL_NUMBER);

	// Le retard de rotation ralentirait la vue arrière : seulement en vue normale.
	const bool bNormalView = !bLookBackHeld && (bAimOffset || (FMath::Abs(CurrentYaw) < 1.f && FMath::Abs(CurrentPitch) < 1.f));
	SpringArm->bEnableCameraRotationLag = bNormalView;
	SpringArm->CameraRotationLagSpeed = Settings.FollowRotationLagSpeed;
}
