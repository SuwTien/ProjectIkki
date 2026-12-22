#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiTownSettings.h"
#include "Data/IkkiZoneSettings.h"
#include "GameFramework/Actor.h"
#include "IkkiTown.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMeshComponent;

/**
 * La ville, à plat : une place dégagée au centre, quatre rues bordées de murs avec des devantures (futures boutiques),
 * et ses portails (lignes VILLE de Data/Portails.csv). Créée par le Game Mode à la place du terrain des zones ;
 * recopiée aux joueurs, puis construite de la même façon sur chaque machine.
 */
UCLASS()
class PROJECTIKKI_API AIkkiTown : public AActor
{
	GENERATED_BODY()

public:
	AIkkiTown();

	UPROPERTY(EditAnywhere, Category = "Ikki")
	FIkkiTownSettings Settings;

	/** Soleil et brume de la ville (seuls réglages de zone utilisés ici). */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	FIkkiZoneSettings Lighting;

	/** Place du joueur numéro Index à l'arrivée, sur la place, les uns à côté des autres (pieds au sol). */
	static FTransform GetSpawnTransform(int32 Index);

protected:
	virtual void BeginPlay() override;

private:
	UInstancedStaticMeshComponent* CreateInstances(const TCHAR* Name, bool bBlocks);

	void BuildGround();
	/** Un côté de la ville : le bord de la place et sa rue, tournés de Side quarts de tour. */
	void BuildSide(int32 Side);
	/** Mur de From à To (face visible côté Inward), avec ses devantures si bShops. */
	void AddFacade(const FVector& From, const FVector& To, const FVector& Inward, int32 Side, bool bShops);
	void SpawnPortals();

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UStaticMeshComponent> Ground;

	/** Disque au centre de la place : le point de rendez-vous. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UStaticMeshComponent> Center;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UInstancedStaticMeshComponent> Tiles;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UInstancedStaticMeshComponent> Walls;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UInstancedStaticMeshComponent> Pillars;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UInstancedStaticMeshComponent> ShopFronts;

	/** Auvents des devantures : une couleur par côté, pour se repérer. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Awnings;
};
