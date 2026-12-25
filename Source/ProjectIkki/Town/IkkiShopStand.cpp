#include "Town/IkkiShopStand.h"

#include "Characters/IkkiLookComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/World.h"
#include "Town/IkkiMerchant.h"

namespace
{
	constexpr int32 StandShelfCount = 2;
	constexpr int32 StandCratesPerShelf = 6;
	constexpr int32 StandFirstShelfBlock = 9;
	constexpr int32 StandBlockCount = StandFirstShelfBlock + StandShelfCount * (1 + StandCratesPerShelf);
	/** Vue de la boutique : distance devant le mur, décalage pour mettre le marchand à gauche, hauteur, angle. */
	const FVector StandViewLocation(330.f, -180.f, 170.f);
	constexpr float StandViewAngle = 60.f;
	/** Épaisseur du fond, des côtés et du plafond, en cm. */
	constexpr float StandShell = 20.f;
	constexpr float StandCounterHeight = 100.f;
	const FVector StandChestSize(110.f, 180.f, 90.f);
}

AIkkiShopStand::AIkkiShopStand()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	for (int32 Index = 0; Index < StandBlockCount; ++Index)
	{
		Blocks.Add(UIkkiVisualLibrary::CreateBlock(this, GetRootComponent(), *FString::Printf(TEXT("Block%d"), Index),
			FVector::ZeroVector, FVector::OneVector, true));
	}

	ClickPlane = CreateDefaultSubobject<UBoxComponent>(TEXT("ClickPlane"));
	ClickPlane->SetupAttachment(GetRootComponent());
	ClickPlane->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ClickPlane->SetCollisionResponseToAllChannels(ECR_Ignore);
	ClickPlane->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	ClickPlane->SetGenerateOverlapEvents(false);

	Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(GetRootComponent());
	Lamp->SetMobility(EComponentMobility::Movable);
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetIntensity(20.f);
	Lamp->SetAttenuationRadius(700.f);
	Lamp->SetCastShadows(false);

	ShopView = CreateDefaultSubobject<UCameraComponent>(TEXT("ShopView"));
	ShopView->SetupAttachment(GetRootComponent());
	ShopView->SetRelativeLocationAndRotation(StandViewLocation, FRotator(0.f, 180.f, 0.f));
	ShopView->SetFieldOfView(StandViewAngle);
}

void AIkkiShopStand::Setup(const FIkkiTownShop& InShop, float InWidth)
{
	Shop = InShop;
	Width = InWidth;
}

FVector AIkkiShopStand::GetLabelLocation() const
{
	return GetActorLocation() + FVector(0.f, 0.f, IsInWall() ? 480.f : 190.f);
}

void AIkkiShopStand::BeginPlay()
{
	Super::BeginPlay();
	if (IsInWall())
	{
		BuildNiche();
		SpawnMerchant();
	}
	else
	{
		BuildChest();
	}
}

void AIkkiShopStand::PlaceBlock(UStaticMeshComponent* Block, const FVector& Location, const FVector& Size, const FLinearColor& Color)
{
	Block->SetRelativeLocation(Location);
	Block->SetRelativeScale3D(Size / 100.f);
	UIkkiVisualLibrary::ApplyColor(Block, Color);
}

void AIkkiShopStand::BuildNiche()
{
	const FLinearColor Inside = Shop.Color * 0.35f + FLinearColor(0.08f, 0.08f, 0.08f);
	const FLinearColor Metal(0.02f, 0.06f, 0.08f);
	const FLinearColor Neon = FMath::Lerp(Shop.Color, FLinearColor::White, 0.6f);
	const float OuterDepth = Depth + StandShell;
	const float Middle = OpeningHeight * 0.5f;

	// L'ouverture est à X = 0 (la face du mur), le renfoncement derrière.
	PlaceBlock(Blocks[0], FVector(-Depth - StandShell * 0.5f, 0.f, Middle), FVector(StandShell, Width, OpeningHeight), Inside);
	PlaceBlock(Blocks[1], FVector(-OuterDepth * 0.5f, -(Width + StandShell) * 0.5f, Middle), FVector(OuterDepth, StandShell, OpeningHeight), Inside);
	PlaceBlock(Blocks[2], FVector(-OuterDepth * 0.5f, (Width + StandShell) * 0.5f, Middle), FVector(OuterDepth, StandShell, OpeningHeight), Inside);
	PlaceBlock(Blocks[3], FVector(-OuterDepth * 0.5f, 0.f, OpeningHeight + StandShell * 0.5f), FVector(OuterDepth, Width + 2.f * StandShell, StandShell), Inside);
	// Le comptoir ferme toute la largeur : on n'entre pas dans la boutique.
	PlaceBlock(Blocks[4], FVector(-60.f, 0.f, StandCounterHeight * 0.5f), FVector(60.f, Width, StandCounterHeight), Metal);
	PlaceBlock(Blocks[5], FVector(-55.f, 0.f, StandCounterHeight + 4.f), FVector(80.f, Width, 8.f), Shop.Color);
	PlaceBlock(Blocks[6], FVector(90.f, 0.f, 390.f), FVector(200.f, Width + 120.f, 25.f), Shop.Color);
	Blocks[6]->SetRelativeRotation(FRotator(-15.f, 0.f, 0.f));
	// Traits clairs : sous le bord de l'auvent et au pied du comptoir.
	PlaceBlock(Blocks[7], FVector(188.f, 0.f, 350.f), FVector(10.f, Width + 60.f, 10.f), Neon);
	PlaceBlock(Blocks[8], FVector(-27.f, 0.f, 14.f), FVector(8.f, Width, 8.f), Neon);
	BuildShelves();

	Lamp->SetLightColor(FMath::Lerp(Shop.Color, FLinearColor::White, 0.75f));
	Lamp->SetRelativeLocation(FVector(-30.f, 0.f, OpeningHeight - 40.f));

	// Plus large et plus haut que la boutique : facile à viser de loin.
	ClickPlane->SetRelativeLocation(FVector(20.f, 0.f, 250.f));
	ClickPlane->SetBoxExtent(FVector(10.f, Width * 0.5f + 150.f, 250.f));
}

void AIkkiShopStand::BuildShelves()
{
	constexpr float ShelfDepth = 50.f;
	constexpr float CrateSize = 45.f;
	const float ShelfX = -Depth + ShelfDepth * 0.5f;
	const FLinearColor ShelfColor(0.05f, 0.14f, 0.17f);
	int32 BlockIndex = StandFirstShelfBlock;
	for (int32 Shelf = 0; Shelf < StandShelfCount; ++Shelf)
	{
		const float ShelfZ = 130.f + 95.f * Shelf;
		PlaceBlock(Blocks[BlockIndex++], FVector(ShelfX, 0.f, ShelfZ), FVector(ShelfDepth, Width, 6.f), ShelfColor);
		for (int32 Crate = 0; Crate < StandCratesPerShelf; ++Crate)
		{
			// Réparties sur la largeur, un peu plus claires une fois sur deux.
			const float CrateY = Width * ((Crate + 0.5f) / StandCratesPerShelf - 0.5f);
			PlaceBlock(Blocks[BlockIndex++], FVector(ShelfX, CrateY, ShelfZ + 3.f + CrateSize * 0.5f), FVector(CrateSize),
				Shop.Color * ((Crate + Shelf) % 2 == 0 ? 0.6f : 1.f));
		}
	}
}

void AIkkiShopStand::BuildChest()
{
	const FVector& Size = StandChestSize;
	const FLinearColor Wood(0.25f, 0.13f, 0.06f);
	PlaceBlock(Blocks[0], FVector(0.f, 0.f, Size.Z * 0.35f), FVector(Size.X, Size.Y, Size.Z * 0.7f), Wood);
	PlaceBlock(Blocks[1], FVector(0.f, 0.f, Size.Z * 0.86f), FVector(Size.X + 8.f, Size.Y + 8.f, Size.Z * 0.28f), Wood * 1.4f);
	// Ferrures et serrure, de la couleur du tableau.
	PlaceBlock(Blocks[2], FVector(0.f, -Size.Y * 0.33f, Size.Z * 0.5f), FVector(Size.X + 12.f, 14.f, Size.Z * 1.04f), Shop.Color);
	PlaceBlock(Blocks[3], FVector(0.f, Size.Y * 0.33f, Size.Z * 0.5f), FVector(Size.X + 12.f, 14.f, Size.Z * 1.04f), Shop.Color);
	PlaceBlock(Blocks[4], FVector(Size.X * 0.5f + 5.f, 0.f, Size.Z * 0.68f), FVector(10.f, 26.f, 30.f), Shop.Color);
	for (int32 Index = 5; Index < Blocks.Num(); ++Index)
	{
		Blocks[Index]->SetVisibility(false);
		Blocks[Index]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	Lamp->SetVisibility(false);

	// Tout autour : on l'ouvre de n'importe quel côté.
	ClickPlane->SetRelativeLocation(FVector(0.f, 0.f, 200.f));
	ClickPlane->SetBoxExtent(FVector(140.f, 170.f, 200.f));
}

void AIkkiShopStand::SpawnMerchant()
{
	const FTransform Spot(GetActorRotation(), GetActorTransform().TransformPosition(FVector(-170.f, 0.f, AIkkiTownCharacter::HalfHeight)));
	AIkkiMerchant* Merchant = GetWorld()->SpawnActorDeferred<AIkkiMerchant>(AIkkiMerchant::StaticClass(), Spot, this, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Merchant->GetLook()->SetLookId(Shop.LookId);
	Merchant->FinishSpawning(Spot);
}
