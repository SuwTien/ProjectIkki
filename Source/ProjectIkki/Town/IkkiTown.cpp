#include "Town/IkkiTown.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/World.h"
#include "Town/IkkiShopCatalog.h"
#include "Town/IkkiShopStand.h"
#include "World/IkkiWarpPortal.h"
#include "World/IkkiZoneCatalog.h"
#include "World/IkkiZoneLighting.h"

namespace
{
	constexpr int32 TownSideCount = 4;

	/** Épaisseur des dalles posées sur le sol, en cm : assez pour les voir, trop peu pour gêner la marche. */
	constexpr float TownTileThickness = 2.f;

	/** Bloc (cube de 100 cm) : centre, taille en cm, orientation. */
	FTransform MakeTownBlock(const FVector& Location, const FVector& Size, const FQuat& Rotation = FQuat::Identity)
	{
		return FTransform(Rotation, Location, Size / 100.f);
	}
}

AIkkiTown::AIkkiTown()
{
	bReplicates = true;
	bAlwaysRelevant = true;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// Grand sol de 2 km : l'horizon reste fermé derrière les murs. Son dessus est à la hauteur 0.
	Ground = UIkkiVisualLibrary::CreateBlock(this, GetRootComponent(), TEXT("Ground"), FVector(0.f, 0.f, -50.f), FVector(2000.f, 2000.f, 1.f), true);
	Center = UIkkiVisualLibrary::CreateBlock(this, GetRootComponent(), TEXT("Center"), FVector(0.f, 0.f, TownTileThickness),
		FVector(12.f, 12.f, 0.04f), false);
	Center->SetStaticMesh(UIkkiVisualLibrary::GetBasicShape(TEXT("Cylinder")));

	Tiles = CreateInstances(TEXT("Tiles"), false);
	Walls = CreateInstances(TEXT("Walls"), true);
	Pillars = CreateInstances(TEXT("Pillars"), true);
	ShopFronts = CreateInstances(TEXT("ShopFronts"), false);
	for (int32 Side = 0; Side < TownSideCount; ++Side)
	{
		Awnings.Add(CreateInstances(*FString::Printf(TEXT("Awnings%d"), Side), false));
	}

	Lighting.SunHeight = 50.f;
	Lighting.SunDirection = 35.f;
	Lighting.SunColor = FLinearColor(1.f, 0.93f, 0.82f);
	Lighting.FogDensity = 0.01f;
}

UInstancedStaticMeshComponent* AIkkiTown::CreateInstances(const TCHAR* Name, bool bBlocks)
{
	UInstancedStaticMeshComponent* Instances = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
	Instances->SetupAttachment(GetRootComponent());
	Instances->SetStaticMesh(UIkkiVisualLibrary::GetBasicShape(TEXT("Cube")));
	Instances->SetCollisionProfileName(bBlocks ? TEXT("BlockAll") : TEXT("NoCollision"));
	return Instances;
}

FTransform AIkkiTown::GetSpawnTransform(int32 Index)
{
	// Rangées de neuf joueurs, en partant du milieu, face à +X.
	constexpr int32 RowSize = 9;
	const FIkkiTownSettings& Plan = GetDefault<AIkkiTown>()->Settings;
	const int32 Column = Index % RowSize;
	const float Side = (Column % 2 == 0) ? 1.f : -1.f;
	return FTransform(FVector(
		-Plan.SpawnDistance - Plan.SpawnSpacing * ((Index / RowSize) % RowSize),
		Side * Plan.SpawnSpacing * ((Column + 1) / 2),
		0.f));
}

void AIkkiTown::BeginPlay()
{
	Super::BeginPlay();

	UIkkiVisualLibrary::ApplyColor(Ground, FLinearColor(0.32f, 0.3f, 0.27f));
	UIkkiVisualLibrary::ApplyColor(Tiles, FLinearColor(0.42f, 0.4f, 0.36f));
	UIkkiVisualLibrary::ApplyColor(Center, FLinearColor(0.75f, 0.55f, 0.2f));
	UIkkiVisualLibrary::ApplyColor(Walls, FLinearColor(0.6f, 0.55f, 0.46f));
	UIkkiVisualLibrary::ApplyColor(Pillars, FLinearColor(0.35f, 0.31f, 0.27f));
	UIkkiVisualLibrary::ApplyColor(ShopFronts, FLinearColor(0.06f, 0.07f, 0.1f));
	static const FLinearColor AwningColors[TownSideCount] = {
		FLinearColor(0.1f, 0.25f, 0.7f), FLinearColor(0.1f, 0.5f, 0.2f), FLinearColor(0.75f, 0.35f, 0.05f), FLinearColor(0.6f, 0.08f, 0.1f) };

	BuildGround();
	for (int32 Side = 0; Side < TownSideCount; ++Side)
	{
		UIkkiVisualLibrary::ApplyColor(Awnings[Side], AwningColors[Side]);
		BuildPlazaSide(Side);
	}
	for (int32 Side = 0; Side < TownSideCount; ++Side)
	{
		BuildStreet(Side);
	}
	if (const FIkkiTownShop* CenterShop = IkkiShops::FindAt(0))
	{
		// Au milieu de la place, tourné vers les joueurs qui arrivent.
		SpawnShop(*CenterShop, FTransform(FRotator(0.f, 180.f, 0.f), FVector::ZeroVector), 0.f);
	}
	IkkiZoneLighting::Apply(GetWorld(), Lighting);
	SpawnPortals();
}

void AIkkiTown::BuildGround()
{
	// Damier de dalles claires sur la place.
	const int32 Count = FMath::Max(1, FMath::RoundToInt(2.f * Settings.PlazaHalfSize / FMath::Max(100.f, Settings.TileSize)));
	const float Size = 2.f * Settings.PlazaHalfSize / Count;
	for (int32 X = 0; X < Count; ++X)
	{
		for (int32 Y = X % 2; Y < Count; Y += 2)
		{
			const FVector Location((X + 0.5f) * Size - Settings.PlazaHalfSize, (Y + 0.5f) * Size - Settings.PlazaHalfSize, 0.f);
			Tiles->AddInstance(MakeTownBlock(Location, FVector(Size, Size, TownTileThickness)));
		}
	}
}

void AIkkiTown::BuildPlazaSide(int32 Side)
{
	const FQuat Turn = FRotator(0.f, Side * 90.f, 0.f).Quaternion();
	const float Plaza = Settings.PlazaHalfSize;
	const float Street = Settings.StreetHalfWidth;

	// Dessiné pour le côté +X, puis tourné ; de gauche à droite, de part et d'autre de la rue.
	const FVector Inward = Turn.RotateVector(FVector(-1.f, 0.f, 0.f));
	AddFacade(Turn.RotateVector(FVector(Plaza, -Plaza, 0.f)), Turn.RotateVector(FVector(Plaza, -Street, 0.f)), Inward, Side, true);
	AddFacade(Turn.RotateVector(FVector(Plaza, Street, 0.f)), Turn.RotateVector(FVector(Plaza, Plaza, 0.f)), Inward, Side, true);
}

void AIkkiTown::BuildStreet(int32 Side)
{
	const FQuat Turn = FRotator(0.f, Side * 90.f, 0.f).Quaternion();
	const float Plaza = Settings.PlazaHalfSize;
	const float Street = Settings.StreetHalfWidth;
	const float End = Plaza + Settings.StreetLength;

	// Dessiné pour la rue qui part vers +X, puis tourné.
	auto Facade = [&](const FVector& From, const FVector& To, const FVector& Inward, bool bShops)
	{
		AddFacade(Turn.RotateVector(From), Turn.RotateVector(To), Turn.RotateVector(Inward), Side, bShops);
	};
	for (const float Hand : { -1.f, 1.f })
	{
		Facade(FVector(Plaza, Hand * Street, 0.f), FVector(End, Hand * Street, 0.f), FVector(0.f, -Hand, 0.f), true);
	}
	Facade(FVector(End, -Street, 0.f), FVector(End, Street, 0.f), FVector(-1.f, 0.f, 0.f), false);

	// Bandes claires en travers de la rue.
	const float Tile = FMath::Max(100.f, Settings.TileSize);
	for (float X = Plaza + 1.5f * Tile; X + 0.5f * Tile <= End; X += 2.f * Tile)
	{
		Tiles->AddInstance(MakeTownBlock(Turn.RotateVector(FVector(X, 0.f, 0.f)), FVector(Tile, 2.f * Street, TownTileThickness), Turn));
	}
}

void AIkkiTown::AddFacade(const FVector& From, const FVector& To, const FVector& Inward, int32 Side, bool bShops)
{
	// Repère du mur : X = vers la rue, Y = le long du mur.
	const FQuat Rotation = FRotationMatrix::MakeFromXZ(Inward, FVector::UpVector).ToQuat();
	const float Length = FVector::Dist(From, To);
	if (!bShops)
	{
		AddWall((From + To) * 0.5f, Rotation, 0.f, Length, 0.f, Settings.WallHeight);
		return;
	}

	const int32 Count = FMath::Max(1, FMath::FloorToInt(Length / FMath::Max(100.f, Settings.ShopWidth)));
	const FVector Step = (To - From) / Count;
	for (int32 Index = 0; Index <= Count; ++Index)
	{
		Pillars->AddInstance(MakeTownBlock(From + Step * Index + FVector::UpVector * (Settings.WallHeight * 0.5f + 15.f),
			FVector(90.f, 90.f, Settings.WallHeight + 30.f), Rotation));
	}
	for (int32 Index = 0; Index < Count; ++Index)
	{
		AddShopPlace(From + Step * (Index + 0.5f), Rotation, Length / Count, Side);
	}
}

void AIkkiTown::AddShopPlace(const FVector& Spot, const FQuat& Rotation, float Width, int32 Side)
{
	const FVector Up = FVector::UpVector;
	const FIkkiTownShop* Shop = IkkiShops::FindAt(NextPlace++);
	if (!Shop)
	{
		// Emplacement libre : vitrine sombre et auvent de la couleur du côté.
		AddWall(Spot, Rotation, 0.f, Width, 0.f, Settings.WallHeight);
		ShopFronts->AddInstance(MakeTownBlock(Spot + Up * 170.f, FVector(20.f, Width * 0.65f, 340.f), Rotation));
		Awnings[Side]->AddInstance(MakeTownBlock(Spot + Rotation.GetAxisX() * 90.f + Up * 390.f, FVector(200.f, Width * 0.75f, 25.f),
			Rotation * FRotator(-15.f, 0.f, 0.f).Quaternion()));
		return;
	}

	// Mur percé : un morceau de chaque côté de l'ouverture et un au-dessus.
	const float Opening = Width * Settings.ShopOpening;
	const float SideWidth = (Width - Opening) * 0.5f;
	for (const float Hand : { -1.f, 1.f })
	{
		AddWall(Spot, Rotation, Hand * (Opening + SideWidth) * 0.5f, SideWidth, 0.f, Settings.WallHeight);
	}
	AddWall(Spot, Rotation, 0.f, Opening, AIkkiShopStand::OpeningHeight, Settings.WallHeight);
	SpawnShop(*Shop, FTransform(Rotation, Spot), Opening);
}

void AIkkiTown::AddWall(const FVector& Spot, const FQuat& Rotation, float Offset, float Width, float Bottom, float Top)
{
	// Le mur est derrière sa face visible (axe X = vers la rue).
	const FVector Location = Spot + Rotation.RotateVector(FVector(-Settings.WallThickness * 0.5f, Offset, (Bottom + Top) * 0.5f));
	Walls->AddInstance(MakeTownBlock(Location, FVector(Settings.WallThickness, Width, Top - Bottom), Rotation));
}

void AIkkiTown::SpawnShop(const FIkkiTownShop& Shop, const FTransform& Transform, float Width)
{
	AIkkiShopStand* Stand = GetWorld()->SpawnActorDeferred<AIkkiShopStand>(AIkkiShopStand::StaticClass(), Transform);
	Stand->Setup(Shop, Width);
	Stand->FinishSpawning(Transform);
}

void AIkkiTown::SpawnPortals()
{
	// Bas de l'anneau un peu enterré : on y entre à pied.
	for (const FIkkiPortalSpot& Spot : IkkiZones::GetPortals(IkkiZones::Town))
	{
		const FTransform Transform(Spot.GetFacing(), FVector(Spot.Position, Settings.PortalRadius * 0.85f),
			FVector(Settings.PortalRadius / AIkkiWarpPortal::Radius));
		AIkkiWarpPortal* Portal = GetWorld()->SpawnActorDeferred<AIkkiWarpPortal>(AIkkiWarpPortal::StaticClass(), Transform);
		Portal->SetDestination(Spot.Destination);
		Portal->FinishSpawning(Transform);
	}
}
