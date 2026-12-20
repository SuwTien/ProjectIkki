#include "Core/IkkiGameMode.h"

#include "Core/IkkiPlayerController.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Flight/IkkiAircraftPawn.h"
#include "UI/IkkiHUD.h"
#include "World/IkkiTestArena.h"

AIkkiGameMode::AIkkiGameMode()
{
	DefaultPawnClass = AIkkiAircraftPawn::StaticClass();
	PlayerControllerClass = AIkkiPlayerController::StaticClass();
	HUDClass = AIkkiHUD::StaticClass();
}

void AIkkiGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	bMenuRequested = !UGameplayStatics::HasOption(Options, TEXT("solo")) && !UGameplayStatics::HasOption(Options, TEXT("listen"));
}

bool AIkkiGameMode::IsMenuMode() const
{
	// Dans l'éditeur à plusieurs joueurs (hôte), le mode réseau n'est pas « seul » : on joue directement.
	return bMenuRequested && GetNetMode() == NM_Standalone;
}

bool AIkkiGameMode::PlayerCanRestart_Implementation(APlayerController* Player)
{
	return !IsMenuMode() && Super::PlayerCanRestart_Implementation(Player);
}

void AIkkiGameMode::StartPlay()
{
	// Ajoute le terrain d'essai avant le démarrage des acteurs (BeginPlay).
	if (!TActorIterator<AIkkiTestArena>(GetWorld()))
	{
		GetWorld()->SpawnActor<AIkkiTestArena>();
	}

	Super::StartPlay();
}

APawn* AIkkiGameMode::SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot)
{
	// Chaque nouveau joueur apparaît à côté du précédent, alternativement à droite et à gauche.
	FTransform SpawnTransform = StartSpot ? StartSpot->GetActorTransform() : FTransform::Identity;
	const int32 Index = SpawnedPlayers++;
	const float Side = (Index % 2 == 0) ? 1.f : -1.f;
	SpawnTransform.AddToTranslation(FVector(0.f, Side * SpawnSpacing * ((Index + 1) / 2), 0.f));
	return SpawnDefaultPawnAtTransform(NewPlayer, SpawnTransform);
}
