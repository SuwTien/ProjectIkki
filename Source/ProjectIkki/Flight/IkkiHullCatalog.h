#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiHullDefinition.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiHullCatalog.generated.h"

/** Modèles 3D des avions, lus au démarrage dans Data/Avions.csv : Id;Modele;Longueur. Chaque vaisseau nomme le sien. */
UCLASS()
class PROJECTIKKI_API UIkkiHullCatalog : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Avion de ce nom, ou nullptr. */
	const FIkkiHullDefinition* Find(FName Id) const;

private:
	TArray<FIkkiHullDefinition> Hulls;
};
