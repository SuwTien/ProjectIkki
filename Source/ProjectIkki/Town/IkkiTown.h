#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiTownSettings.h"
#include "Data/IkkiZoneSettings.h"
#include "GameFramework/Actor.h"
#include "IkkiTown.generated.h"

class UInstancedStaticMeshComponent;
struct FIkkiTownShop;
class UStaticMeshComponent;

/**
 * La ville, à plat : une place dégagée au centre, quatre rues bordées de murs avec des emplacements de boutiques
 * (Data/Boutiques.csv ; un emplacement libre a une devanture fermée) et ses portails (lignes VILLE de Data/Portails.csv).
 * Emplacements, de gauche à droite face au mur : 1 à 4 devant l'arrivée, 5 à 8 à droite, 9 à 12 derrière, 13 à 16 à gauche ;
 * puis les rues dans le même ordre, 8 chacune (4 à gauche en s'éloignant de la place, 4 à droite) : 17 à 48.
 * Créée par le Game Mode à la place du terrain des zones ;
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
	/** Le mur d'un côté de la place, tourné de Side quarts de tour. */
	void BuildPlazaSide(int32 Side);
	/** La rue de ce côté. */
	void BuildStreet(int32 Side);
	/** Mur de From à To (face visible côté Inward), avec ses devantures si bShops. */
	void AddFacade(const FVector& From, const FVector& To, const FVector& Inward, int32 Side, bool bShops);
	/** Un emplacement : boutique encastrée si Boutiques.csv en met une ici, sinon mur plein et devanture fermée. */
	void AddShopPlace(const FVector& Spot, const FQuat& Rotation, float Width, int32 Side);
	/** Morceau de mur : milieu au sol, décalage le long du mur, largeur, bas et haut. */
	void AddWall(const FVector& Spot, const FQuat& Rotation, float Offset, float Width, float Bottom, float Top);
	void SpawnShop(const FIkkiTownShop& Shop, const FTransform& Transform, float Width);
	void SpawnPortals();

	/** Numéro du prochain emplacement pendant la construction. */
	int32 NextPlace = 1;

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
