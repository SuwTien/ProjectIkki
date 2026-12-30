#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiAimSettings.h"
#include "Data/IkkiBoostSettings.h"
#include "Data/IkkiCannonSettings.h"
#include "Data/IkkiFlightSettings.h"
#include "Data/IkkiMissileSettings.h"
#include "Data/IkkiRollSettings.h"
#include "Data/IkkiShipSheet.h"
#include "Data/IkkiStatDefinition.h"
#include "Inventory/IkkiItemBonusMath.h"
#include "Inventory/IkkiLoadout.h"
#include "Skills/IkkiOwnedSkillSet.h"
#include "IkkiLoadoutComponent.generated.h"

/**
 * Équipement de l'avion : le joueur qui pilote envoie ses objets montés (inventaire) au serveur,
 * qui en déduit la classe (celle du vaisseau), vérifie le reste (IkkiLoadoutCheck) et recopie le résultat à tous.
 * Chaque machine applique alors les mêmes effets aux composants : fiche de l'avion et points du pilote
 * (UIkkiShipSheets), pièces montées (IkkiItemEffects), puis maîtrises du pilote (IkkiMasteryEffects).
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiLoadoutComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiLoadoutComponent();

	/** Classe de l'avion (C, B, S, T), une fois connue du serveur ; 0 avant. */
	const FString& GetAircraftClasses() const { return Loadout.AircraftClasses; }

	/** Niveau du pilote (1 avant d'être connu). */
	int32 GetPilotLevel() const { return Loadout.PilotLevel; }

	/** Rang acheté de cette compétence (0 = pas achetée). */
	int32 GetSkillRank(FName SkillId) const;

	/** Compétence achetée, améliorée par les maîtrises du pilote, ou nullptr. Ne pas garder le pointeur. */
	const FIkkiSkillDefinition* FindSkill(FName SkillId) const { return OwnedSkills.Find(SkillId); }

	/** Pièce montée de ce type, ou nullptr. */
	const FIkkiItemDefinition* FindEquipped(EIkkiItemType Type) const;

	/** Pilote seulement : lit l'inventaire et la progression et les envoie au serveur. */
	void SendLocalLoadout();

	/** Fiche du vaisseau piloté. */
	const FIkkiShipSheet& GetShipSheet() const;

	/** Valeur d'une stat : avion + points du pilote + bonus des pièces (en %, sauf vie, bouclier et Flux). */
	float GetStatValue(EIkkiStat Stat) const;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UFUNCTION(Server, Reliable)
	void ServerSetLoadout(const FIkkiLoadout& Requested);

	UFUNCTION()
	void OnRep_Loadout();

	/** Applique l'équipement reçu aux composants de l'avion, à partir de leurs valeurs de base. */
	void ApplyLoadout();

	UPROPERTY(ReplicatedUsing = OnRep_Loadout)
	FIkkiLoadout Loadout;

	/** Préfixes, suffixes et enchantements des pièces montées, recalculés à chaque équipement reçu. */
	FIkkiEquipmentBonuses Bonuses;

	/** Refait en même temps. */
	FIkkiOwnedSkillSet OwnedSkills;

	// Valeurs de base, relevées au démarrage avant tout objet.
	FIkkiFlightSettings BaseFlight;
	FIkkiBoostSettings BaseBoost;
	FIkkiCannonSettings BaseCannon;
	FIkkiMissileSettings BaseMissile;
	FIkkiAimSettings BaseAim;
	FIkkiRollSettings BaseRoll;

	FDelegateHandle ProgressionChangedHandle;
	FDelegateHandle SkillsChangedHandle;
};
