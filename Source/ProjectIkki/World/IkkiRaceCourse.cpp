#include "World/IkkiRaceCourse.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "World/IkkiRaceGate.h"
#include "World/IkkiTerrainComponent.h"
#include "World/IkkiTestArena.h"

AIkkiRaceCourse::AIkkiRaceCourse()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void AIkkiRaceCourse::BeginPlay()
{
	Super::BeginPlay();
	SpawnGates();
	SetNextGate(0);
}

void AIkkiRaceCourse::SpawnGates()
{
	// Tracé fixe autour du départ (qui regarde vers +X), avec des passages bas pour le rase-mottes.
	static const FVector Points[] = {
		FVector(15000.f, 0.f, 5000.f),       // départ et arrivée
		FVector(36000.f, 0.f, 3000.f),
		FVector(66000.f, 12000.f, 1500.f),
		FVector(90000.f, 36000.f, 1200.f),
		FVector(102000.f, 66000.f, 4000.f),
		FVector(90000.f, 96000.f, 8000.f),
		FVector(60000.f, 102000.f, 6000.f),
		FVector(24000.f, 84000.f, 2500.f),
		FVector(0.f, 54000.f, 1500.f),
		FVector(-12000.f, 24000.f, 4000.f),
	};
	const int32 Count = UE_ARRAY_COUNT(Points);

	// D'abord, pas de pilier qui cache ou bouche un anneau.
	TActorIterator<AIkkiTestArena> Arena(GetWorld());
	if (Arena)
	{
		for (const FVector& Point : Points)
		{
			Arena->RemovePillarsNear(Point, AIkkiRaceGate::Radius * 3.f);
		}
	}

	// Jamais dans le sol : on prend le plus haut point du relief sous tout l'anneau (et un peu autour,
	// pour les pentes raides), puis le bas de l'anneau reste au moins 15 m au-dessus.
	const UIkkiTerrainComponent* Terrain = Arena ? Arena->GetTerrain() : nullptr;
	TArray<FVector> Centers;
	for (const FVector& Point : Points)
	{
		const float Ground = Terrain
			? Terrain->GetMaxHeightAround(Point.X, Point.Y, AIkkiRaceGate::Radius * 2.f)
			: GetGroundHeight(Point);
		const float MinZ = FMath::Max(Ground, GetGroundHeight(Point)) + AIkkiRaceGate::Radius + 1500.f;
		Centers.Add(FVector(Point.X, Point.Y, FMath::Max(Point.Z, MinZ)));
	}

	for (int32 Index = 0; Index < Count; ++Index)
	{
		// Chaque anneau fait face à la direction du tracé (du précédent vers le suivant).
		const FVector Previous = Centers[(Index + Count - 1) % Count];
		const FVector Next = Centers[(Index + 1) % Count];
		const FRotator Facing = (Next - Previous).GetSafeNormal().Rotation();
		Gates.Add(GetWorld()->SpawnActor<AIkkiRaceGate>(Centers[Index], Facing));
	}
}

float AIkkiRaceCourse::GetGroundHeight(const FVector& Point) const
{
	// Rayon tiré de très haut vers le bas : la première surface fixe touchée est le sol (ou le relief).
	const FVector Start(Point.X, Point.Y, 1000000.f);
	const FVector End(Point.X, Point.Y, -1000000.f);
	FHitResult Hit;
	FCollisionQueryParams Params(TEXT("IkkiRaceGround"), true);
	return GetWorld()->LineTraceSingleByObjectType(Hit, Start, End, FCollisionObjectQueryParams(ECC_WorldStatic), Params) ? Hit.ImpactPoint.Z : 0.f;
}

FVector AIkkiRaceCourse::GetNextGateLocation() const
{
	return Gates.IsValidIndex(NextGate) && Gates[NextGate] ? Gates[NextGate]->GetActorLocation() : GetActorLocation();
}

float AIkkiRaceCourse::GetCurrentLapTime() const
{
	return bRunning ? GetWorld()->GetTimeSeconds() - LapStartTime : 0.f;
}

void AIkkiRaceCourse::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player || !Gates.IsValidIndex(NextGate) || !Gates[NextGate])
	{
		bHasLastLocation = false;
		return;
	}

	const FVector Location = Player->GetActorLocation();
	if (bHasLastLocation && Gates[NextGate]->HasBeenCrossed(LastPlayerLocation, Location))
	{
		PassGate();
	}
	LastPlayerLocation = Location;
	bHasLastLocation = true;
}

void AIkkiRaceCourse::PassGate()
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (NextGate == 0)
	{
		// Départ, ou arrivée d'un tour complet (qui relance aussitôt un nouveau tour).
		if (bRunning)
		{
			LastLap = Now - LapStartTime;
			BestLap = BestLap > 0.f ? FMath::Min(BestLap, LastLap) : LastLap;
		}
		bRunning = true;
		LapStartTime = Now;
	}
	SetNextGate((NextGate + 1) % Gates.Num());
}

void AIkkiRaceCourse::SetNextGate(int32 Index)
{
	NextGate = Index;
	for (int32 GateIndex = 0; GateIndex < Gates.Num(); ++GateIndex)
	{
		if (Gates[GateIndex])
		{
			Gates[GateIndex]->SetHighlighted(GateIndex == NextGate);
		}
	}
}
