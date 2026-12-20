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

	virtual void StartPlay() override;
	virtual APawn* SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot) override;

private:
	/** Écart entre les avions des joueurs au départ, en cm (pour ne pas apparaître l'un dans l'autre). */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float SpawnSpacing = 3000.f;

	int32 SpawnedPlayers = 0;
};
