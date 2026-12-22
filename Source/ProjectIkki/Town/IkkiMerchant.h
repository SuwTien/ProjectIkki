#pragma once

#include "CoreMinimal.h"
#include "Town/IkkiTownCharacter.h"
#include "IkkiMerchant.generated.h"

/** Un marchand derrière son comptoir : le personnage de la ville, immobile. Créé sur chaque machine, jamais recopié par le réseau. */
UCLASS()
class PROJECTIKKI_API AIkkiMerchant : public AIkkiTownCharacter
{
	GENERATED_BODY()

public:
	AIkkiMerchant();
};
