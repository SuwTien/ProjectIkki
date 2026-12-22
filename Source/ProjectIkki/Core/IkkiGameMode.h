#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "IkkiGameMode.generated.h"

/**
 * Mode de jeu de Project Ikki : désigne l'avion du joueur, son contrôleur et le HUD,
 * et ajoute le terrain d'essai si le niveau n'en contient pas.
 */
UCLASS()
class PROJECTIKKI_API AIkkiGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AIkkiGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void StartPlay() override;
	virtual bool PlayerCanRestart_Implementation(APlayerController* Player) override;

	/**
	 * Menu d'accueil : partie seule lancée sans « ?solo » (démarrage du jeu, retour au menu).
	 * Pas d'avion, le terrain sert de décor. Une partie en ligne ou « ?solo » joue directement.
	 */
	bool IsMenuMode() const;
	virtual APawn* SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot) override;

private:
	/** Écart entre les avions des joueurs au départ, en cm (pour ne pas apparaître l'un dans l'autre). */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float SpawnSpacing = 3000.f;

	int32 SpawnedPlayers = 0;
	bool bMenuRequested = false;

	/** Zone demandée par l'adresse (« ?zone=N »), index de IkkiZones. */
	int32 ZoneIndex = 0;

	/** Zone d'où vient le groupe (option ?from=), ou IkkiZones::NoZone. */
	int32 FromZone = -2;
};
