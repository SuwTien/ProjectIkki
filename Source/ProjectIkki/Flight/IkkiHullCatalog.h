#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiHullDefinition.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiHullCatalog.generated.h"

/** Modèles 3D des avions, un par classe, lus au démarrage dans Data/Avions.csv : Classe;Modele;Longueur. */
UCLASS()
class PROJECTIKKI_API UIkkiHullCatalog : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Modèle de cette classe, ou nullptr. */
	const FIkkiHullDefinition* Find(TCHAR AircraftClass) const;

private:
	TArray<FIkkiHullDefinition> Hulls;
};
