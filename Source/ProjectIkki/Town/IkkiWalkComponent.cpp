#include "Town/IkkiWalkComponent.h"

#include "Core/IkkiNetLibrary.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"

UIkkiWalkComponent::UIkkiWalkComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UIkkiWalkComponent::BeginPlay()
{
	Super::BeginPlay();

	// Sur toutes les machines : le serveur et le joueur doivent calculer la même marche.
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr)
	{
		Movement->MaxWalkSpeed = Settings.WalkSpeed;
		Movement->RotationRate = FRotator(0.f, Settings.TurnSpeed, 0.f);
		Movement->bOrientRotationToMovement = true;
	}
}

void UIkkiWalkComponent::AddLookInput(const FVector2D& MouseDelta)
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	AController* Controller = Pawn ? Pawn->GetController() : nullptr;
	if (!Controller)
	{
		return;
	}
	FRotator View = Controller->GetControlRotation();
	View.Yaw += MouseDelta.X * Settings.LookSensitivity;
	View.Pitch = FMath::Clamp(FRotator::NormalizeAxis(View.Pitch) + MouseDelta.Y * Settings.LookSensitivity, Settings.MinPitch, Settings.MaxPitch);
	View.Roll = 0.f;
	Controller->SetControlRotation(View);
}

void UIkkiWalkComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || MoveInput.IsNearlyZero() || !IkkiNet::IsLocallySimulated(Pawn))
	{
		return;
	}
	// À plat, selon le cap de la caméra seulement.
	const FRotationMatrix Heading(FRotator(0.f, Pawn->GetControlRotation().Yaw, 0.f));
	const FVector Direction = Heading.GetUnitAxis(EAxis::X) * MoveInput.X + Heading.GetUnitAxis(EAxis::Y) * MoveInput.Y;
	Pawn->AddMovementInput(Direction.GetSafeNormal());
}
