#include "World/IkkiTestArena.h"
#include "World/IkkiRaceCourse.h"
#include "World/IkkiTrainingTarget.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Math/RandomStream.h"

AIkkiTestArena::AIkkiTestArena()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Ground = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ground"));
	Ground->SetupAttachment(GetRootComponent());
	Ground->SetStaticMesh(UIkkiVisualLibrary::GetBasicShape(TEXT("Plane")));
	Ground->SetCollisionProfileName(TEXT("BlockAll"));

	Pillars = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Pillars"));
	Pillars->SetupAttachment(GetRootComponent());
	Pillars->SetStaticMesh(UIkkiVisualLibrary::GetBasicShape(TEXT("Cube")));
	Pillars->SetCollisionProfileName(TEXT("BlockAll"));
}

void AIkkiTestArena::BeginPlay()
{
	Super::BeginPlay();

	// Le plan de base fait 1 m de côté. Légèrement sous zéro pour ne pas scintiller avec un sol déjà présent.
	Ground->SetRelativeLocation(FVector(0.f, 0.f, -5.f));
	Ground->SetRelativeScale3D(FVector(GroundSize / 100.f, GroundSize / 100.f, 1.f));

	UIkkiVisualLibrary::ApplyColor(Ground, FLinearColor(0.18f, 0.32f, 0.16f));
	UIkkiVisualLibrary::ApplyColor(Pillars, FLinearColor(0.55f, 0.55f, 0.6f));

	BuildPillars();
	EnsureLighting();
	SpawnTrainingTargets();
	GetWorld()->SpawnActor<AIkkiRaceCourse>();
}

void AIkkiTestArena::SpawnTrainingTargets()
{
	// Quelques cibles devant le point de départ (qui regarde vers +X), à des hauteurs variées.
	static const FVector Locations[] = {
		FVector(30000.f, 0.f, 5000.f),
		FVector(45000.f, -8000.f, 6500.f),
		FVector(45000.f, 9000.f, 3500.f),
		FVector(70000.f, -2000.f, 9000.f),
		FVector(-20000.f, 15000.f, 5000.f),
	};
	for (const FVector& Location : Locations)
	{
		GetWorld()->SpawnActor<AIkkiTrainingTarget>(Location, FRotator(0.f, 180.f, 0.f));
	}
}

void AIkkiTestArena::RemovePillarsNear(const FVector& Location, float Radius)
{
	for (int32 Index = Pillars->GetInstanceCount() - 1; Index >= 0; --Index)
	{
		FTransform Transform;
		Pillars->GetInstanceTransform(Index, Transform, true);
		if (FVector::DistSquaredXY(Transform.GetLocation(), Location) <= FMath::Square(Radius))
		{
			Pillars->RemoveInstance(Index);
		}
	}
}

void AIkkiTestArena::BuildPillars()
{
	FRandomStream Random(42);
	const int32 Count = FMath::FloorToInt(PillarAreaHalfSize / PillarSpacing);

	for (int32 X = -Count; X <= Count; ++X)
	{
		for (int32 Y = -Count; Y <= Count; ++Y)
		{
			if (X == 0 && Y == 0)
			{
				continue; // Laisse le point de départ dégagé.
			}

			const float Height = Random.FRandRange(2000.f, 15000.f);
			const float Width = Random.FRandRange(600.f, 1500.f);
			const FVector Jitter(Random.FRandRange(-0.3f, 0.3f) * PillarSpacing, Random.FRandRange(-0.3f, 0.3f) * PillarSpacing, 0.f);
			const FVector Location = FVector(X * PillarSpacing, Y * PillarSpacing, Height * 0.5f) + Jitter;

			Pillars->AddInstance(FTransform(FRotator::ZeroRotator, Location, FVector(Width / 100.f, Width / 100.f, Height / 100.f)), true);
		}
	}
}

void AIkkiTestArena::EnsureLighting()
{
	UWorld* World = GetWorld();

	if (!TActorIterator<ADirectionalLight>(World))
	{
		ADirectionalLight* Sun = World->SpawnActorDeferred<ADirectionalLight>(
			ADirectionalLight::StaticClass(), FTransform(FRotator(-40.f, 30.f, 0.f)));
		if (UDirectionalLightComponent* SunLight = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
		{
			SunLight->SetMobility(EComponentMobility::Movable);
			SunLight->SetAtmosphereSunLight(true);
		}
		Sun->FinishSpawning(FTransform(FRotator(-40.f, 30.f, 0.f)));
	}

	if (!TActorIterator<ASkyAtmosphere>(World))
	{
		World->SpawnActor<ASkyAtmosphere>();
	}

	if (!TActorIterator<ASkyLight>(World))
	{
		ASkyLight* Sky = World->SpawnActorDeferred<ASkyLight>(ASkyLight::StaticClass(), FTransform::Identity);
		if (USkyLightComponent* SkyLight = Sky->GetLightComponent())
		{
			SkyLight->SetMobility(EComponentMobility::Movable);
			SkyLight->bRealTimeCapture = true;
		}
		Sky->FinishSpawning(FTransform::Identity);
	}
}
