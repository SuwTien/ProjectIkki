#include "World/IkkiRaceCourse.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "World/IkkiRaceGate.h"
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
		FVector(60000.f, 0.f, 3000.f),
		FVector(110000.f, 20000.f, 1500.f),
		FVector(150000.f, 60000.f, 1200.f),
		FVector(170000.f, 110000.f, 4000.f),
		FVector(150000.f, 160000.f, 8000.f),
		FVector(100000.f, 170000.f, 6000.f),
		FVector(40000.f, 140000.f, 2500.f),
		FVector(0.f, 90000.f, 1500.f),
		FVector(-20000.f, 40000.f, 4000.f),
	};
	const int32 Count = UE_ARRAY_COUNT(Points);

	// Jamais dans le sol : le bas de l'anneau reste au moins à 5 m au-dessus.
	TArray<FVector> Centers;
	for (const FVector& Point : Points)
	{
		Centers.Add(FVector(Point.X, Point.Y, FMath::Max(Point.Z, AIkkiRaceGate::Radius + 500.f)));
	}

	TActorIterator<AIkkiTestArena> Arena(GetWorld());
	for (int32 Index = 0; Index < Count; ++Index)
	{
		// Chaque anneau fait face à la direction du tracé (du précédent vers le suivant).
		const FVector Previous = Centers[(Index + Count - 1) % Count];
		const FVector Next = Centers[(Index + 1) % Count];
		const FRotator Facing = (Next - Previous).GetSafeNormal().Rotation();
		Gates.Add(GetWorld()->SpawnActor<AIkkiRaceGate>(Centers[Index], Facing));

		// Pas de pilier qui cache ou bouche l'anneau.
		if (Arena)
		{
			Arena->RemovePillarsNear(Centers[Index], AIkkiRaceGate::Radius * 3.f);
		}
	}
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
