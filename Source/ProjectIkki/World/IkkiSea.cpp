#include "World/IkkiSea.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"

namespace
{
	/** Épaisseur du bloc solide, en cm : assez pour qu'un avion très rapide ne le traverse pas. */
	constexpr float SeaSolidDepth = 5000.f;
	/** Côté du plan de base du moteur, en cm. */
	constexpr float SeaPlaneSize = 100.f;
}

AIkkiSea::AIkkiSea()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Surface = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Surface"));
	Surface->SetupAttachment(GetRootComponent());
	Surface->SetStaticMesh(UIkkiVisualLibrary::GetBasicShape(TEXT("Plane")));
	Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Surface->SetCastShadow(false);

	Solid = CreateDefaultSubobject<UBoxComponent>(TEXT("Solid"));
	Solid->SetupAttachment(GetRootComponent());
	Solid->SetCollisionProfileName(TEXT("BlockAll"));

	ApplySize();
}

void AIkkiSea::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplySize();
}

void AIkkiSea::ApplySize()
{
	Surface->SetRelativeScale3D(FVector(Size / SeaPlaneSize, Size / SeaPlaneSize, 1.f));
	Solid->SetBoxExtent(FVector(Size * 0.5f, Size * 0.5f, SeaSolidDepth * 0.5f));
	Solid->SetRelativeLocation(FVector(0.f, 0.f, -SeaSolidDepth * 0.5f));
}
