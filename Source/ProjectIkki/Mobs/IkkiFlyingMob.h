#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"
#include "Data/IkkiMobSettings.h"
#include "GameFramework/Actor.h"
#include "Mobs/IkkiMobLeg.h"
#include "IkkiFlyingMob.generated.h"

class UStaticMeshComponent;
class UIkkiHealthComponent;
class UIkkiTargetableComponent;
class UIkkiTerrainComponent;

/**
 * Mob volant simple : se balade de point en point au-dessus du relief, sans tirer.
 * On peut le cibler et l'abattre ; il réapparaît ailleurs après un délai.
 * En ligne : le serveur choisit les chemins (IkkiMobWander) et décide de la vie et de la mort ;
 * chaque machine calcule la position à partir du chemin recopié (FIkkiMobLeg).
 */
UCLASS()
class PROJECTIKKI_API AIkkiFlyingMob : public AActor
{
	GENERATED_BODY()

public:
	AIkkiFlyingMob();

	/** Serveur, avant FinishSpawning : réglages, relief de la zone et graine du hasard. */
	void Setup(const FIkkiMobSettings& InSettings, UIkkiTerrainComponent* InTerrain, float InZoneHalfSize, int32 Seed);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UStaticMeshComponent* CreateBlock(const TCHAR* Name, const FVector& Location, const FVector& Scale);
	float GetNetTime() const;
	void StartNextLeg();
	void HandleDeath(AActor* DeadActor);
	void Reappear();
	void ApplyDown();

	UFUNCTION()
	void OnRep_Down() { ApplyDown(); }

	/** Chemin en cours, choisi par le serveur. */
	UPROPERTY(Replicated)
	FIkkiMobLeg Leg;

	/** Abattu, en attente de réapparition. */
	UPROPERTY(ReplicatedUsing = OnRep_Down)
	bool bDown = false;

	/** Couleur, recopiée aux joueurs (les réglages restent sur le serveur). */
	UPROPERTY(Replicated)
	FLinearColor Color = FLinearColor::White;

	/** Taille de la fiche, recopiée aux joueurs. */
	UPROPERTY(Replicated)
	float MobScale = 1.f;

	/** Vie maximale, recopiée aux joueurs (pour la jauge de la cible). */
	UPROPERTY(Replicated)
	float MaxHealth = 150.f;

	FIkkiMobSettings Settings;
	TWeakObjectPtr<UIkkiTerrainComponent> Terrain;
	float ZoneHalfSize = 0.f;
	FRandomStream Random;
	FTimerHandle RespawnTimer;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TArray<TObjectPtr<UStaticMeshComponent>> Blocks;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiTargetableComponent> Targetable;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiHealthComponent> Health;
};
