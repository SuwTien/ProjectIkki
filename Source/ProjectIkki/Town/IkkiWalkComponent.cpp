#include "Town/IkkiWalkComponent.h"

#include "Components/SkeletalMeshComponent.h"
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
		Settings.RunSpeed = FMath::Max3(1.f, Settings.WalkSpeed, Settings.RunSpeed);
		Movement->MaxWalkSpeed = Settings.RunSpeed;
		// La commande réduite de la marche réduit aussi l'accélération : on compense, la marche démarre comme avant.
		Movement->MaxAcceleration *= Settings.RunSpeed / FMath::Max(1.f, Settings.WalkSpeed);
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
	UpdateAnimationRate();

	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || MoveInput.IsNearlyZero() || !IkkiNet::IsLocallySimulated(Pawn))
	{
		return;
	}
	// À plat, selon le cap de la caméra seulement.
	const FRotationMatrix Heading(FRotator(0.f, Pawn->GetControlRotation().Yaw, 0.f));
	const FVector Direction = Heading.GetUnitAxis(EAxis::X) * MoveInput.X + Heading.GetUnitAxis(EAxis::Y) * MoveInput.Y;
	Pawn->AddMovementInput(Direction.GetSafeNormal(), bRunning ? 1.f : Settings.WalkSpeed / Settings.RunSpeed);
}

void UIkkiWalkComponent::UpdateAnimationRate() const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr)
	{
		Mesh->GlobalAnimRateScale = FMath::Max(1.f, Character->GetVelocity().Size2D() / FMath::Max(1.f, Settings.WalkSpeed));
	}
}
