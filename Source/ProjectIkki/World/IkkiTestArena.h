#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"
#include "GameFramework/Actor.h"
#include "IkkiTestArena.generated.h"

class UInstancedStaticMeshComponent;
class UIkkiTerrainComponent;
struct FIkkiMobGroup;
struct FIkkiPortalSpot;
class UIkkiZoneBoundsComponent;

/**
 * Une zone : pose les portails, pads, bords et mobs. Si la zone a un niveau Unreal (Niveau de Zones.csv), le sol, le décor
 * et la lumière viennent de lui ; sinon l'arène les fabrique : un grand sol avec relief, une forêt de piliers pour sentir la vitesse,
 * et un éclairage de base si le niveau n'en a pas. Créé automatiquement par le Game Mode.
 */
UCLASS()
class PROJECTIKKI_API AIkkiTestArena : public AActor
{
	GENERATED_BODY()

public:
	AIkkiTestArena();

	/** Demi-côté du sol, en cm (les murs des bords sont un peu à l'intérieur). */
	float GetHalfSize() const;

	UIkkiTerrainComponent* GetTerrain() const;

	/** Zone à construire (index de IkkiZones). À appeler avant la fin de l'apparition ; recopié aux joueurs. */
	void SetZone(int32 InZoneIndex) { ZoneIndex = InZoneIndex; }
	int32 GetZone() const { return ZoneIndex; }

	/** Point d'arrivée de qui vient de la zone FromZone par un portail (devant le portail du retour). Faux sans portail du retour. */
	bool GetArrivalTransform(int32 FromZone, FTransform& OutTransform) const;
	FString GetZoneName() const;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Retire les piliers dont le pied est à moins de Radius (à plat) de Location (anneaux de course). */
	void RemovePillarsNear(const FVector& Location, float Radius);

protected:
	virtual void BeginPlay() override;

private:
	void BuildPillars();
	FVector GetPortalLocation(const FIkkiPortalSpot& Spot) const;
	void SpawnPortals();
	/** Pads d'atterrissage (Data/Pads.csv), posés sur le relief. */
	void SpawnPads();
	/** Serveur seulement : les mobs sont recopiés aux joueurs. */
	void SpawnMobs();
	/** Serveur : un groupe de mobs autour d'un point au hasard. */
	void SpawnMobPack(const FIkkiMobGroup& Group, float PlayableHalfSize, FRandomStream& Random);

	UPROPERTY(Replicated)
	int32 ZoneIndex = 0;

	/** Espacement des piliers, en cm. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float PillarSpacing = 25000.f;

	/** Demi-largeur de la zone couverte de piliers, en cm. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float PillarAreaHalfSize = 800000.f;

	/** Hauteur libre sous un portail, au-dessus du plus haut relief proche, en cm. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float PortalClearance = 3000.f;

	/** Hauteur du dessus d'un pad au-dessus du plus haut relief sous lui, en cm. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float PadClearance = 500.f;

	/** Distance entre le portail du retour et l'avion qui arrive par lui, en cm. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float PortalArrivalDistance = 30000.f;

	/** Profondeur du pied des piliers sous le sol (pour les pentes), en cm. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float PillarSink = 1500.f;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiTerrainComponent> Terrain;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UInstancedStaticMeshComponent> Pillars;

	/** Murs invisibles et plafond aux bords de la zone. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UIkkiZoneBoundsComponent> Bounds;
};
