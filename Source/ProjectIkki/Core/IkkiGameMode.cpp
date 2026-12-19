#include "Core/IkkiGameMode.h"

#include "Core/IkkiPlayerController.h"
#include "Engine/World.h"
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

void AIkkiGameMode::StartPlay()
{
	// Ajoute le terrain d'essai avant le démarrage des acteurs (BeginPlay).
	if (!TActorIterator<AIkkiTestArena>(GetWorld()))
	{
		GetWorld()->SpawnActor<AIkkiTestArena>();
	}

	Super::StartPlay();
}
