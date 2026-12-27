#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiSupply.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiSupplyRules.generated.h"

/** Une ligne de Data/Ravitaillement.csv. */
struct FIkkiSupplyRule
{
	/** Quantité quand c'est plein ; 0 = donnée ailleurs (vie, bouclier et Flux : fiche de l'avion et points du pilote). */
	int32 Maximum = 0;
	/** Crédits pour passer de vide à plein. */
	int32 FullPrice = 0;
	/** Points regagnés par seconde en vol (vie et bouclier ; celle du Flux est dans la fiche de l'avion). */
	float Recharge = 0.f;
};

/**
 * Ravitaillement, lu dans Data/Ravitaillement.csv (Element;Classe;Maximum;Prix;Recharge) : taille des réserves
 * de munitions, prix d'un plein et recharge en vol, pour chaque classe d'avion (C, B, T, S, ou * pour toutes).
 */
UCLASS()
class PROJECTIKKI_API UIkkiSupplyRules : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Règle de la première de ces classes qui en a une, sinon celle de toutes les classes, sinon tout à zéro. */
	FIkkiSupplyRule Get(EIkkiSupply Supply, const FString& Classes) const;

private:
	/** Par élément, puis par classe. */
	TMap<TCHAR, FIkkiSupplyRule> Rules[IkkiSupplyCount];
};
