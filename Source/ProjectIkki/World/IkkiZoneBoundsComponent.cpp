#include "World/IkkiZoneBoundsComponent.h"

#include "Components/BoxComponent.h"
#include "Engine/CollisionProfile.h"

void UIkkiZoneBoundsComponent::Build(float HalfSize)
{
	InnerHalfSize = HalfSize - Inset;
	const float HalfThickness = Thickness * 0.5f;
	const float Outer = InnerHalfSize + HalfThickness;
	const float Floor = -20000.f; // Les murs descendent sous le relief le plus bas.
	const float WallHalfHeight = (CeilingHeight - Floor) * 0.5f;
	const float WallCenterZ = Floor + WallHalfHeight;
	const float Span = Outer + HalfThickness;

	AddWall(FVector(Outer, 0.f, WallCenterZ), FVector(HalfThickness, Span, WallHalfHeight));
	AddWall(FVector(-Outer, 0.f, WallCenterZ), FVector(HalfThickness, Span, WallHalfHeight));
	AddWall(FVector(0.f, Outer, WallCenterZ), FVector(Span, HalfThickness, WallHalfHeight));
	AddWall(FVector(0.f, -Outer, WallCenterZ), FVector(Span, HalfThickness, WallHalfHeight));
	AddWall(FVector(0.f, 0.f, CeilingHeight + HalfThickness), FVector(Span, Span, HalfThickness));
}

void UIkkiZoneBoundsComponent::AddWall(const FVector& Center, const FVector& HalfExtent)
{
	UBoxComponent* Wall = NewObject<UBoxComponent>(GetOwner());
	Wall->SetupAttachment(this);
	Wall->SetBoxExtent(HalfExtent, false);
	Wall->SetRelativeLocation(Center);
	Wall->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Wall->SetHiddenInGame(true);
	Wall->RegisterComponent();
	Walls.Add(Wall);
}
