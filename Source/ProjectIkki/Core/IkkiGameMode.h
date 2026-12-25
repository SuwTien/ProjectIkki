#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "IkkiGameMode.generated.h"

class UIkkiWarpVoteComponent;

/**
 * Mode de jeu de Project Ikki : désigne l'avion du joueur, son contrôleur et le HUD,
 * et ajoute le terrain de la zone, ou la ville (où l'avion devient un petit personnage).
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

	/** En ville : on marche avec un personnage au lieu de voler. C'est aussi le départ sans « ?zone= ». */
	bool IsTownMode() const;

	virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;
	virtual APawn* SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot) override;
	virtual void Logout(AController* Exiting) override;
	/** Nom annoncé par un joueur (celui de son personnage), coupé à la longueur permise. */
	virtual void ChangeName(AController* Controller, const FString& NewName, bool bNameChange) override;
	virtual void FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation) override;

private:
	/** Partie reprise depuis l'accueil : remet le joueur de cette machine là où il avait quitté (UIkkiPlaceMemory). */
	void ResumeLocalPlayer();

	/** Écart entre les avions des joueurs au départ, en cm (pour ne pas apparaître l'un dans l'autre). */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float SpawnSpacing = 3000.f;

	/** Vote du groupe quand un joueur passe un portail. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiWarpVoteComponent> WarpVote;

	int32 SpawnedPlayers = 0;
	bool bMenuRequested = false;

	/** Zone demandée par l'adresse (« ?zone=N ») : index de IkkiZones, ou IkkiZones::Town. */
	int32 ZoneIndex = -1;

	/** Zone d'où vient le groupe (option ?from=), ou IkkiZones::NoZone. */
	int32 FromZone = -2;
};
