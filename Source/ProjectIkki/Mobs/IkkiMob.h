#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"
#include "Data/IkkiMobSettings.h"
#include "GameFramework/Actor.h"
#include "Mobs/IkkiMobLeg.h"
#include "Mobs/IkkiMobRoam.h"
#include "IkkiMob.generated.h"

class UStaticMeshComponent;
class UIkkiHealthComponent;
class UIkkiTargetableComponent;
class UIkkiTerrainComponent;
class UIkkiMobAttackComponent;
class UIkkiMobGuardComponent;
class UIkkiNameTagComponent;
class AIkkiMobShot;

/**
 * Base des mobs : se balade de point en point, sans tirer. On peut le cibler et l'abattre ; il lâche son butin
 * et réapparaît ailleurs après un délai. Les variantes (volant, au sol) donnent la silhouette et la façon de bouger.
 * En ligne : le serveur choisit les chemins et décide de la vie et de la mort ; chaque machine calcule
 * la position à partir du chemin recopié (FIkkiMobLeg).
 */
UCLASS(Abstract)
class PROJECTIKKI_API AIkkiMob : public AActor
{
	GENERATED_BODY()

public:
	AIkkiMob();

	/** Serveur, avant FinishSpawning : fiche, relief de la zone, coin de balade (groupe) et graine du hasard. */
	void Setup(const FIkkiMobSettings& InSettings, UIkkiTerrainComponent* InTerrain, float InZoneHalfSize, const FIkkiMobRoam& InRoam, int32 Seed);

	/** Chaque machine : le mob fonce lui-même (brique KAMIKAZE). Il suit ce tir, toujours visible, ciblable et destructible. */
	void StartCharge(AIkkiMobShot& Shot);
	/** Chaque machine : la charge est finie ici (touché, décor, bout de course). Le serveur retire le mob ; ailleurs il est caché en attendant. */
	void EndCharge();
	bool IsCharging() const;

	/** Serveur : fin de la charge, le mob disparaît sans butin, puis réapparaît. */
	void Sacrifice();

	/** Serveur : les autres mobs du même groupe (entraide). */
	void SetPackMates(const TArray<AIkkiMob*>& Mates);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Variante (serveur) : prochain bout de chemin depuis From. */
	virtual FIkkiMobLeg PickNextLeg(const UIkkiTerrainComponent& Ground, const FVector& From, float Now) PURE_VIRTUAL(AIkkiMob::PickNextLeg, return FIkkiMobLeg(););

	/** Variante (serveur) : point de réapparition au hasard dans la zone. */
	virtual FVector PickSpawnPoint(const UIkkiTerrainComponent& Ground) PURE_VIRTUAL(AIkkiMob::PickSpawnPoint, return FVector::ZeroVector;);

	/** Variante : position à cet instant (par défaut : le long du chemin). */
	virtual FVector GetLocationAt(float Now) const { return Leg.GetLocation(Now); }

	/** Variante : orientation voulue (par défaut : vers la fin du chemin, nez peu levé). */
	virtual FRotator GetWantedRotation() const;

	/** Pour les constructeurs des variantes : un bloc de la silhouette. */
	UStaticMeshComponent* CreateBlock(const TCHAR* Name, const FVector& Location, const FVector& Scale);

	/** Relief de la zone : donné par le serveur, retrouvé par les joueurs (relief reconstruit chez chacun). */
	const UIkkiTerrainComponent* GetTerrain() const;

	/** Chemin en cours, choisi par le serveur. */
	UPROPERTY(Replicated)
	FIkkiMobLeg Leg;

	/** Silhouette en blocs de la variante. */
	const TArray<TObjectPtr<UStaticMeshComponent>>& GetBlocks() const { return Blocks; }

	FIkkiMobSettings Settings;
	float ZoneHalfSize = 0.f;
	/** Où il se balade (autour du point de son groupe) et s'il fuit. */
	FIkkiMobRoam Roam;
	FRandomStream Random;

private:
	float GetNetTime() const;
	void StartNextLeg(const FVector& From);
	void HandleDeath(AActor* DeadActor);
	/** Serveur : abattu ou sacrifié, en attente de réapparition. */
	void GoDown();
	void HandleDamaged(AActor* DamageInstigator);
	/** Réaction à un tir sur lui ou sur son groupe : riposte ou fuite selon le comportement. */
	void ReactToAttacker(AActor* DamageInstigator);
	void StopFleeing();
	void Reappear();
	void ApplyDown();

	UFUNCTION()
	void OnRep_Down() { ApplyDown(); }

	/** Serveur : dernier à l'avoir touché, qui gagne l'expérience s'il l'abat. */
	TWeakObjectPtr<AActor> LastAttacker;

	/** Tir qui porte le mob pendant sa charge, propre à chaque machine. */
	TWeakObjectPtr<AIkkiMobShot> ChargeShot;

	/** Abattu, en attente de réapparition. */
	UPROPERTY(ReplicatedUsing = OnRep_Down)
	bool bDown = false;

	/** Couleur, recopiée aux joueurs (la fiche reste sur le serveur). */
	UPROPERTY(Replicated)
	FLinearColor Color = FLinearColor::White;

	/** Taille de la fiche, recopiée aux joueurs. */
	UPROPERTY(Replicated)
	float MobScale = 1.f;

	/** Vie maximale, recopiée aux joueurs (pour la jauge de la cible). */
	UPROPERTY(Replicated)
	float MaxHealth = 150.f;

	/** Nom et niveau de la fiche, recopiés aux joueurs (étiquette au-dessus du mob). */
	UPROPERTY(Replicated)
	FString MobName;

	UPROPERTY(Replicated)
	int32 MobLevel = 0;

	/** Évasion de la fiche, recopiée aux joueurs : chacun tire ses touches chez lui. */
	UPROPERTY(Replicated)
	float MobEvasion = 0.f;

	mutable TWeakObjectPtr<UIkkiTerrainComponent> Terrain;
	FTimerHandle RespawnTimer;
	FTimerHandle FleeTimer;
	TArray<TWeakObjectPtr<AIkkiMob>> PackMates;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TArray<TObjectPtr<UStaticMeshComponent>> Blocks;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiTargetableComponent> Targetable;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiHealthComponent> Health;

	/** Comportement et attaque de la fiche (Data/Attaques.csv). */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiMobAttackComponent> Attack;

	/** Évasion et écart de niveau face aux tirs des joueurs. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiMobGuardComponent> Guard;

	/** Nom affiché au-dessus. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiNameTagComponent> NameTag;
};
