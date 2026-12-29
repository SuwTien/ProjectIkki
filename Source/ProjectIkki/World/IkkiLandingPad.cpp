#include "World/IkkiLandingPad.h"

#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace
{
	/** Le survol compte un peu au-delà du bord ; l'avion, lui, se pose un peu en deçà. En cm. */
	constexpr float PadOverflyMargin = 1500.f;
	constexpr float PadEdgeMargin = 600.f;
	/** Hauteur sous laquelle un avion est considéré posé sur le pad, en cm. */
	constexpr float PadParkedHeight = 600.f;
	constexpr float PadBorderWidth = 300.f;
	constexpr float PadMarkHeight = 10.f;
	/** Cube de base : 100 cm de côté. */
	constexpr float PadCube = 100.f;
}

AIkkiLandingPad::AIkkiLandingPad()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Body = UIkkiVisualLibrary::CreateBlock(this, GetRootComponent(), TEXT("Body"), FVector::ZeroVector, FVector::OneVector, true);
	SetDepth(2000.f);

	auto AddMark = [this](const TCHAR* Name, float X, float Y, float SizeX, float SizeY)
	{
		Marks.Add(UIkkiVisualLibrary::CreateBlock(this, GetRootComponent(), Name, FVector(X, Y, 0.f),
			FVector(SizeX, SizeY, PadMarkHeight * 2.f) / PadCube, false));
	};
	const float EdgeX = HalfLength - PadBorderWidth * 0.5f;
	const float EdgeY = HalfWidth - PadBorderWidth * 0.5f;
	AddMark(TEXT("Front"), EdgeX, 0.f, PadBorderWidth, HalfWidth * 2.f);
	AddMark(TEXT("Back"), -EdgeX, 0.f, PadBorderWidth, HalfWidth * 2.f);
	AddMark(TEXT("Right"), 0.f, EdgeY, HalfLength * 2.f, PadBorderWidth);
	AddMark(TEXT("Left"), 0.f, -EdgeY, HalfLength * 2.f, PadBorderWidth);
	// Un grand H au milieu.
	AddMark(TEXT("MarkLeft"), 0.f, -900.f, 2800.f, PadBorderWidth);
	AddMark(TEXT("MarkRight"), 0.f, 900.f, 2800.f, PadBorderWidth);
	AddMark(TEXT("MarkBar"), 0.f, 0.f, PadBorderWidth, 1800.f);
}

void AIkkiLandingPad::BeginPlay()
{
	Super::BeginPlay();
	UIkkiVisualLibrary::ApplyColor(Body, FLinearColor(0.08f, 0.09f, 0.11f));
	for (UStaticMeshComponent* Mark : Marks)
	{
		UIkkiVisualLibrary::ApplyColor(Mark, FLinearColor(0.1f, 0.9f, 0.85f));
	}
}

void AIkkiLandingPad::SetDepth(float Depth)
{
	Body->SetRelativeLocation(FVector(0.f, 0.f, -Depth * 0.5f));
	Body->SetRelativeScale3D(FVector(HalfLength * 2.f, HalfWidth * 2.f, Depth) / PadCube);
}

FVector AIkkiLandingPad::ClampInside(const FVector& Location) const
{
	FVector Local = GetActorTransform().InverseTransformPosition(Location);
	const double LimitX = HalfLength - PadEdgeMargin;
	const double LimitY = HalfWidth - PadEdgeMargin;
	Local.X = FMath::Clamp(Local.X, -LimitX, LimitX);
	Local.Y = FMath::Clamp(Local.Y, -LimitY, LimitY);
	return GetActorTransform().TransformPosition(Local);
}

AIkkiLandingPad* AIkkiLandingPad::FindUnder(const UWorld* World, const FVector& Location, float MaxHeight)
{
	for (TActorIterator<AIkkiLandingPad> It(World); It; ++It)
	{
		const FVector Local = It->GetActorTransform().InverseTransformPosition(Location);
		if (FMath::Abs(Local.X) <= HalfLength + PadOverflyMargin && FMath::Abs(Local.Y) <= HalfWidth + PadOverflyMargin
			&& Local.Z >= 0.0 && Local.Z <= MaxHeight)
		{
			return *It;
		}
	}
	return nullptr;
}

bool AIkkiLandingPad::IsParkedOnPad(const AActor& Plane)
{
	return FindUnder(Plane.GetWorld(), Plane.GetActorLocation(), PadParkedHeight) != nullptr;
}
