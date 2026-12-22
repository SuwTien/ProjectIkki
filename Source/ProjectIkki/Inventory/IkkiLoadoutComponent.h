#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiFlightSettings.h"
#include "Data/IkkiStatDefinition.h"
#include "IkkiLoadoutComponent.generated.h"

/** Classe et équipement monté d'un avion, tels qu'envoyés au serveur puis recopiés à tous. */
USTRUCT()
struct FIkkiLoadout
{
	GENERATED_BODY()

	/** Lettre de la classe (C, B, S, T), déduite de l'armure par le serveur ; 0 sans armure. */
	UPROPERTY()
	uint8 AircraftClass = 0;

	/** Un identifiant par type d'objet (None = case vide). */
	UPROPERTY()
	TArray<FName> Equipped;

	/** Niveau de la classe pilotée (compétences). */
	UPROPERTY()
	int32 ClassLevel = 1;

	/** Points placés dans chaque stat pour l'armure montée (ordre de EIkkiStat). */
	UPROPERTY()
	TArray<int32> StatPoints;

	/** Compétences achetées pour cette classe et leur rang (deux listes de même taille). */
	UPROPERTY()
	TArray<FName> SkillIds;

	UPROPERTY()
	TArray<int32> SkillRanks;
};

/**
 * Équipement de l'avion : le joueur qui pilote envoie ses objets montés (inventaire) au serveur,
 * qui en déduit la classe (celle de l'armure), vérifie le reste (existe, va dans cette case, convient
 * à la classe) et recopie
 * le résultat à tous. Chaque machine applique alors les mêmes effets (IkkiItemEffects) aux
 * composants : vitesses, vie, dégâts du canon et des missiles, portée de verrouillage.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiLoadoutComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiLoadoutComponent();

	/** Classe de l'avion (C, B, S, T), une fois connue du serveur ; 0 avant. */
	TCHAR GetAircraftClass() const { return static_cast<TCHAR>(Loadout.AircraftClass); }

	/** Niveau de la classe pilotée (1 avant d'être connu). */
	int32 GetClassLevel() const { return Loadout.ClassLevel; }

	/** Rang acheté de cette compétence (0 = pas achetée). */
	int32 GetSkillRank(FName SkillId) const;

	/** Valeur d'une stat d'après les points placés (Data/Stats.csv) : % pour attaque, défense, évasion ; PV pour la vie. */
	float GetStatValue(EIkkiStat Stat) const;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** Pilote seulement : lit l'inventaire et l'envoie au serveur. */
	void SendLocalLoadout();

	UFUNCTION(Server, Reliable)
	void ServerSetLoadout(const FIkkiLoadout& Requested);

	UFUNCTION()
	void OnRep_Loadout();

	/** Applique l'équipement reçu aux composants de l'avion, à partir de leurs valeurs de base. */
	void ApplyLoadout();

	UPROPERTY(ReplicatedUsing = OnRep_Loadout)
	FIkkiLoadout Loadout;

	// Valeurs de base, relevées au démarrage avant tout objet.
	FIkkiFlightSettings BaseFlight;
	float BaseMaxHealth = 0.f;
	float BaseCannonDamage = 0.f;
	float BaseMissileDamage = 0.f;
	float BaseRange = 0.f;

	FDelegateHandle InventoryChangedHandle;
	FDelegateHandle ProgressionChangedHandle;
	FDelegateHandle SkillsChangedHandle;
};
