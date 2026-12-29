#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiConditionComponent.generated.h"

/**
 * Sur l'avion : l'usure passe d'une map à l'autre. En arrivant, le pilote envoie au serveur l'état gardé sur son PC
 * (UIkkiAircraftCondition), une fois l'équipement connu ; ensuite il y note l'état de l'avion pendant le vol.
 * Le serveur y fait aussi remonter la vie et le bouclier (colonne Recharge de Ravitaillement.csv).
 * Les munitions sont comptées chez le pilote seulement, comme les tirs.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiConditionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiConditionComponent();

	/** L'avion a repris son état : ce qu'il perd ensuite est vraiment perdu. */
	bool IsRestored() const { return bRestored; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** Pilote : envoie l'état gardé et remet ses munitions. */
	void Restore();
	/** Serveur : vie et bouclier qui remontent, une fois par seconde. */
	void Regenerate(float DeltaTime);
	/** Pilote : note l'état actuel. */
	void Record();
	/** Pilote : remonte chaque arme au moins à cette part. */
	void EnsureAmmo(float MinCannon, float MinMissile);

	/** Pilote : rachat sur un pad, à mettre dans l'avion. */
	void ApplyPurchase();

	/** Serveur : rachat ; refusé si l'avion n'est pas sur un pad. Ne fait que remonter. */
	UFUNCTION(Server, Reliable)
	void ServerResupply(float HealthRatio, float ShieldRatio, float FluxRatio);

	UFUNCTION(Server, Reliable)
	void ServerRestore(float HealthRatio, float ShieldRatio, float FluxRatio);

	/** Le serveur a appliqué l'état envoyé : avant cela, la vie reçue est celle d'un avion neuf, à ne pas noter. */
	UPROPERTY(Replicated)
	bool bRestored = false;

	bool bSent = false;
	bool bWasDead = false;
	/** Pilote : jusqu'à cette heure, vie, bouclier et Flux rachetés attendent la réponse du serveur et ne sont pas notés. */
	double VitalsHeldUntil = 0.0;
	FDelegateHandle BoughtHandle;
	float TimeToSave = 0.f;
	float TimeToRegenerate = 0.f;
};
