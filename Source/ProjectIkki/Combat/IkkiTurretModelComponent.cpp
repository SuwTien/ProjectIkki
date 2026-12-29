#include "Combat/IkkiTurretModelComponent.h"

#include "Combat/IkkiTurretComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "GameFramework/Actor.h"

namespace
{
	const FLinearColor TurretColor(0.18f, 0.2f, 0.23f);
	/** Les formes de base du moteur font 100 cm. */
	constexpr float TurretShapeSize = 100.f;
	constexpr float TurretBarrelWidth = 0.28f;
}

UIkkiTurretModelComponent::UIkkiTurretModelComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetVisibleFlag(false);
}

void UIkkiTurretModelComponent::CreateParts(UObject* InOwner, const UIkkiTurretComponent& InTurret)
{
	SetRelativeLocation(FVector(0.f, 0.f, InTurret.Settings.PivotHeight));
	UStaticMeshComponent* Dome = UIkkiVisualLibrary::CreateBlock(InOwner, this, TEXT("TurretDome"), FVector::ZeroVector, FVector(1.3f, 1.3f, 1.f), false);
	Dome->SetStaticMesh(UIkkiVisualLibrary::GetBasicShape(TEXT("Sphere")));
	const float Length = InTurret.Settings.BarrelLength;
	UStaticMeshComponent* Barrel = UIkkiVisualLibrary::CreateBlock(InOwner, this, TEXT("TurretBarrel"), FVector(Length * 0.5f, 0.f, 0.f),
		FVector(Length / TurretShapeSize, TurretBarrelWidth, TurretBarrelWidth), false);
	Dome->SetVisibleFlag(false);
	Barrel->SetVisibleFlag(false);
}

void UIkkiTurretModelComponent::BeginPlay()
{
	Super::BeginPlay();
	Turret = GetOwner()->FindComponentByClass<UIkkiTurretComponent>();
	if (Turret.IsValid())
	{
		AddTickPrerequisiteComponent(Turret.Get());
	}
	TArray<USceneComponent*> Parts;
	GetChildrenComponents(false, Parts);
	for (USceneComponent* Part : Parts)
	{
		UIkkiVisualLibrary::ApplyColor(Cast<UStaticMeshComponent>(Part), TurretColor);
	}
}

void UIkkiTurretModelComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const bool bShown = Turret.IsValid() && Turret->IsDeployed();
	if (bShown != GetVisibleFlag())
	{
		SetVisibility(bShown, true);
	}
	if (bShown)
	{
		SetWorldRotation(Turret->GetCannonRotation());
	}
}
