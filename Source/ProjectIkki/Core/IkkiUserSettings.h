#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "IkkiUserSettings.generated.h"

/** Réglages du joueur (menu « Réglages »), gardés sur son PC d'une partie à l'autre. */
UCLASS()
class PROJECTIKKI_API UIkkiUserSettings : public USaveGame
{
	GENERATED_BODY()

public:
	/** Multiplie la sensibilité de la souris des réglages de vol (1 = normal). */
	UPROPERTY()
	float MouseSensitivity = 1.f;

	static constexpr float MinMouseSensitivity = 0.25f;
	static constexpr float MaxMouseSensitivity = 10.f;

	/** Réglages enregistrés, ou valeurs par défaut s'il n'y en a pas encore. */
	static UIkkiUserSettings* Load();
	void Save();
};
