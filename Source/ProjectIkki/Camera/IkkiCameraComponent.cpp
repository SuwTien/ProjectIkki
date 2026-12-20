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
	if (Arm.IsValid())
	{
		NormalArmLength = Arm->TargetArmLength;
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

	const float TargetLength = bLookBackHeld ? Settings.LookBackArmLength : NormalArmLength;
	SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, TargetLength, DeltaTime, Speed);

	// Le retard de rotation ralentirait la vue arrière : seulement en vue normale.
	// Le retard de suivi (position) reste toujours actif, sinon la caméra recule d'un coup au retour.
	const bool bNormalView = !bLookBackHeld && FMath::Abs(CurrentYaw) < 1.f && FMath::Abs(CurrentPitch) < 1.f;
	SpringArm->bEnableCameraRotationLag = bNormalView;
	SpringArm->CameraRotationLagSpeed = Settings.FollowRotationLagSpeed;
}
