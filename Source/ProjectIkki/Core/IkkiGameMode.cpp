#include "Core/IkkiGameMode.h"

#include "Characters/IkkiCharacterRoster.h"
#include "Characters/IkkiPlaceMemory.h"
#include "Core/IkkiPlayerController.h"
#include "Core/IkkiPlayerState.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Flight/IkkiAircraftPawn.h"
#include "Formation/IkkiFormationComponent.h"
#include "Network/IkkiWarpVoteComponent.h"
#include "Town/IkkiTown.h"
#include "Town/IkkiTownCharacter.h"
#include "UI/IkkiHUD.h"
#include "World/IkkiTestArena.h"
#include "World/IkkiZoneCatalog.h"

AIkkiGameMode::AIkkiGameMode()
{
	DefaultPawnClass = AIkkiAircraftPawn::StaticClass();
	PlayerControllerClass = AIkkiPlayerController::StaticClass();
	PlayerStateClass = AIkkiPlayerState::StaticClass();
	HUDClass = AIkkiHUD::StaticClass();
	WarpVote = CreateDefaultSubobject<UIkkiWarpVoteComponent>(TEXT("WarpVote"));

	// Changement de zone sans couper la connexion : sinon chaque joueur doit se reconnecter pendant que l'hôte
	// charge encore, et par Steam il est renvoyé à l'accueil (test à deux du 25/12).
	bUseSeamlessTravel = true;
}

void AIkkiGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	ZoneIndex = UGameplayStatics::GetIntOption(Options, TEXT("zone"), IkkiZones::Town);
	// Venu par un portail : zone de départ, pour arriver devant le portail du retour.
	FromZone = UGameplayStatics::GetIntOption(Options, TEXT("from"), IkkiZones::NoZone);
	bMenuRequested = !UGameplayStatics::HasOption(Options, TEXT("solo")) && !UGameplayStatics::HasOption(Options, TEXT("listen"));

	// Play lancé dans l'éditeur depuis le niveau d'une zone : on y vole tout de suite, sans passer par l'accueil.
	if (const int32 LevelZone = IkkiZones::FindByLevel(GetWorld()); LevelZone != IkkiZones::NoZone && !UGameplayStatics::HasOption(Options, TEXT("zone")))
	{
		ZoneIndex = LevelZone;
		bMenuRequested = false;
	}
}

bool AIkkiGameMode::IsMenuMode() const
{
	// Dans l'éditeur à plusieurs joueurs (hôte), le mode réseau n'est pas « seul » : on joue directement.
	return bMenuRequested && GetNetMode() == NM_Standalone;
}

bool AIkkiGameMode::IsTownMode() const
{
	return ZoneIndex == IkkiZones::Town && !IsMenuMode();
}

UClass* AIkkiGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
	return IsTownMode() ? AIkkiTownCharacter::StaticClass() : Super::GetDefaultPawnClassForController_Implementation(InController);
}

bool AIkkiGameMode::PlayerCanRestart_Implementation(APlayerController* Player)
{
	return !IsMenuMode() && Super::PlayerCanRestart_Implementation(Player);
}

void AIkkiGameMode::StartPlay()
{
	// Ajoute la ville ou le terrain de la zone avant le démarrage des acteurs (BeginPlay). Le menu a la première zone pour décor.
	if (IsTownMode())
	{
		GetWorld()->SpawnActor<AIkkiTown>();
	}
	else if (!TActorIterator<AIkkiTestArena>(GetWorld()))
	{
		AIkkiTestArena* Arena = GetWorld()->SpawnActorDeferred<AIkkiTestArena>(AIkkiTestArena::StaticClass(), FTransform::Identity);
		Arena->SetZone(FMath::Max(0, ZoneIndex));
		Arena->FinishSpawning(FTransform::Identity);
	}

	Super::StartPlay();
	ResumeLocalPlayer();
}

void AIkkiGameMode::FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation)
{
	Super::FinishRestartPlayer(NewPlayer, StartRotation);
	ResumeLocalPlayer();
}

void AIkkiGameMode::Logout(AController* Exiting)
{
	// Un joueur quitte la partie (pas un changement de map) : ses coéquipiers sont prévenus.
	if (UIkkiFormationComponent* Formation = Exiting ? Exiting->FindComponentByClass<UIkkiFormationComponent>() : nullptr)
	{
		Formation->NotifyPlayerLeft();
	}
	Super::Logout(Exiting);
}

void AIkkiGameMode::ChangeName(AController* Controller, const FString& NewName, bool bNameChange)
{
	Super::ChangeName(Controller, NewName.Left(UIkkiCharacterRoster::MaxNameLength), bNameChange);
}

void AIkkiGameMode::ResumeLocalPlayer()
{
	// Le joueur peut arriver avant ou après la construction de la zone : on attend que les deux soient prêts.
	// Fait avant la première image : les portails ne voient pas l'avion sauter d'un point à l'autre.
	APlayerController* Player = GetGameInstance()->GetFirstLocalPlayerController(GetWorld());
	if (GetWorld()->HasBegunPlay() && Player && Player->GetPawn())
	{
		GetGameInstance()->GetSubsystem<UIkkiPlaceMemory>()->Resume(Player);
	}
}

APawn* AIkkiGameMode::SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot)
{
	if (IsTownMode())
	{
		FTransform TownSpawn = AIkkiTown::GetSpawnTransform(SpawnedPlayers++);
		TownSpawn.AddToTranslation(FVector(0.f, 0.f, AIkkiTownCharacter::HalfHeight + 5.f));
		return SpawnDefaultPawnAtTransform(NewPlayer, TownSpawn);
	}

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
