#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiTownShop.h"
#include "GameFramework/Actor.h"
#include "IkkiShopStand.generated.h"

class UBoxComponent;
class UCameraComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/**
 * Une boutique de la ville (ligne de Data/Boutiques.csv), axe X = vers les joueurs. Encastrée dans un mur : renfoncement,
 * comptoir et marchand ; à la place 0, un coffre posé au milieu de la place. Un grand plan invisible devant reçoit le clic
 * (UIkkiInteractComponent). Créée par AIkkiTown sur chaque machine, sans réseau.
 */
UCLASS()
class PROJECTIKKI_API AIkkiShopStand : public AActor
{
	GENERATED_BODY()

public:
	AIkkiShopStand();

	/** À appeler avant FinishSpawning. InWidth = largeur de l'ouverture dans le mur, en cm (0 = coffre sur la place). */
	void Setup(const FIkkiTownShop& InShop, float InWidth);

	const FIkkiTownShop& GetShop() const { return Shop; }

	/** Vrai dans un mur, faux au milieu de la place. */
	bool IsInWall() const { return Width > 0.f; }

	/** Où écrire le nom, au-dessus de la boutique. */
	FVector GetLabelLocation() const;

	/** Hauteur de l'ouverture, et profondeur du renfoncement, en cm. */
	static constexpr float OpeningHeight = 340.f;
	static constexpr float Depth = 300.f;

protected:
	virtual void BeginPlay() override;

private:
	void BuildNiche();
	/** Étagères au fond, avec des caisses de la couleur de la boutique. */
	void BuildShelves();
	void BuildChest();
	void SpawnMerchant();

	/** Place un bloc : centre et taille, en cm. */
	static void PlaceBlock(UStaticMeshComponent* Block, const FVector& Location, const FVector& Size, const FLinearColor& Color);

	/** Pièces du renfoncement : fond, côtés, plafond, comptoir, dessus du comptoir, auvent, néon, étagères et marchandises. Le coffre réutilise les premières. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TArray<TObjectPtr<UStaticMeshComponent>> Blocks;

	/** Le plan invisible à cliquer : les personnages le traversent. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UBoxComponent> ClickPlane;

	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UPointLightComponent> Lamp;

	/** Vue de la boutique ouverte : le marchand à gauche, la page à droite. */
	UPROPERTY(VisibleAnywhere, Category = "Ikki")
	TObjectPtr<UCameraComponent> ShopView;

	FIkkiTownShop Shop;
	float Width = 0.f;
};
