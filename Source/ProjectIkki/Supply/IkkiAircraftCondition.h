#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiSupply.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiAircraftCondition.generated.h"

class UIkkiAircraftConditionSave;

/**
 * État de l'avion entre deux vols (vie, bouclier, Flux, munitions), gardé sur le PC pour le personnage choisi, et son rachat.
 * L'avion y prend son état en arrivant sur une map et l'y note pendant le vol (UIkkiConditionComponent).
 * Gardé en parts de 0 à 1 : changer de vaisseau ne donne ni n'enlève rien.
 */
UCLASS()
class PROJECTIKKI_API UIkkiAircraftCondition : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Part restante, de 0 (vide) à 1 (plein). */
	float GetRatio(EIkkiSupply Supply) const;

	/** Pendant le vol : note la part restante, sans écrire sur le disque (voir Save). */
	void SetRatio(EIkkiSupply Supply, float Ratio);
	void Save() const;

	bool IsFull(EIkkiSupply Supply) const;
	/** Quelque chose est à racheter. */
	bool NeedsSupply() const;

	/** Crédits pour refaire le plein de cet élément, selon ce qui manque (0 = déjà plein). */
	int32 GetPrice(EIkkiSupply Supply) const;
	int32 GetTotalPrice() const;

	/** Après chaque achat : l'avion posé sur un pad reprend tout de suite cet état (UIkkiConditionComponent). */
	FSimpleMulticastDelegate OnBought;

	enum class EBuyResult : uint8 { Filled, PartlyFilled, NoCredits };

	/** Refait le plein, ou ce que les crédits permettent. */
	EBuyResult Buy(EIkkiSupply Supply);
	EBuyResult BuyAll();

private:
	/** Un autre personnage est choisi : relire sa sauvegarde. */
	void Load();
	EBuyResult Fill(EIkkiSupply Supply);

	UPROPERTY()
	TObjectPtr<UIkkiAircraftConditionSave> Saved;
};
