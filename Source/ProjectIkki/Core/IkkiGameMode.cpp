#include "Core/IkkiGameMode.h"

#include "Core/IkkiPlayerController.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Flight/IkkiAircraftPawn.h"
#include "UI/IkkiHUD.h"
#include "World/IkkiTestArena.h"
#include "World/IkkiZoneCatalog.h"

AIkkiGameMode::AIkkiGameMode()
{
	DefaultPawnClass = AIkkiAircraftPawn::StaticClass();
	PlayerControllerClass = AIkkiPlayerController::StaticClass();
	HUDClass = AIkkiHUD::StaticClass();
}

void AIkkiGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	ZoneIndex = UGameplayStatics::GetIntOption(Options, TEXT("zone"), 0);
	// Venu par un portail : zone de départ, pour arriver devant le portail du retour.
	FromZone = UGameplayStatics::GetIntOption(Options, TEXT("from"), IkkiZones::NoZone);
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
		AIkkiTestArena* Arena = GetWorld()->SpawnActorDeferred<AIkkiTestArena>(AIkkiTestArena::StaticClass(), FTransform::Identity);
		Arena->SetZone(ZoneIndex);
		Arena->FinishSpawning(FTransform::Identity);
	}

	Super::StartPlay();
}

APawn* AIkkiGameMode::SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot)
{
	// Chaque nouveau joueur apparaît à côté du précédent, alternativement à droite et à gauche :
	// devant le portail du retour si le groupe vient d'une autre zone, sinon au départ de la zone.
	FTransform SpawnTransform = StartSpot ? StartSpot->GetActorTransform() : FTransform::Identity;
	TActorIterator<AIkkiTestArena> Arena(GetWorld());
	FTransform ArrivalTransform;
	if (FromZone != IkkiZones::NoZone && Arena && Arena->GetArrivalTransform(FromZone, ArrivalTransform))
	{
		SpawnTransform = ArrivalTransform;
	}
	const int32 Index = SpawnedPlayers++;
	const float Side = (Index % 2 == 0) ? 1.f : -1.f;
	SpawnTransform.AddToTranslation(SpawnTransform.GetRotation().GetRightVector() * (Side * SpawnSpacing * ((Index + 1) / 2)));
	return SpawnDefaultPawnAtTransform(NewPlayer, SpawnTransform);
}
