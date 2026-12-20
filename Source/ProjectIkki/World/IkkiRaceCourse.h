#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IkkiRaceCourse.generated.h"

class AIkkiRaceGate;

/**
 * Course à points de passage : place les anneaux d'un tracé fixe et suit le tour du joueur.
 * L'anneau 0 sert de départ et d'arrivée. Passer le départ lance le chrono ; il faut passer
 * les anneaux dans l'ordre (un anneau raté ne compte pas) et revenir au départ, ce qui
 * termine le tour et en relance un autre.
 * Pour l'instant un seul joueur (le joueur local) ; la course en ligne viendra avec le réseau.
 */
UCLASS()
class PROJECTIKKI_API AIkkiRaceCourse : public AActor
{
	GENERATED_BODY()

public:
	AIkkiRaceCourse();

	bool IsRunning() const { return bRunning; }
	int32 GetGateCount() const { return Gates.Num(); }

	/** Anneau à passer maintenant (0 = départ ou arrivée). */
	int32 GetNextGateIndex() const { return NextGate; }
	FVector GetNextGateLocation() const;

	float GetCurrentLapTime() const;
	float GetLastLapTime() const { return LastLap; }
	float GetBestLapTime() const { return BestLap; }

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	void SpawnGates();
	float GetGroundHeight(const FVector& Point) const;
	void PassGate();
	void SetNextGate(int32 Index);

	UPROPERTY()
	TArray<TObjectPtr<AIkkiRaceGate>> Gates;

	int32 NextGate = 0;
	bool bRunning = false;
	float LapStartTime = 0.f;
	float LastLap = 0.f;
	float BestLap = 0.f;

	FVector LastPlayerLocation = FVector::ZeroVector;
	bool bHasLastLocation = false;
};
