#include "World/IkkiShipPreview.h"

#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"

AIkkiShipPreview::AIkkiShipPreview()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	UIkkiVisualLibrary::CreatePlaceholderShip(this, GetRootComponent(), Blocks);
}

void AIkkiShipPreview::BeginPlay()
{
	Super::BeginPlay();
	for (UStaticMeshComponent* Block : Blocks)
	{
		UIkkiVisualLibrary::ApplyColor(Block, UIkkiVisualLibrary::GetShipColor());
	}
}

void AIkkiShipPreview::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AddActorLocalRotation(FRotator(0.f, TurnRate * DeltaSeconds, 0.f));
}
