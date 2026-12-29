#include "World/IkkiTestArena.h"

#include "Mobs/IkkiMobCatalog.h"
#include "World/IkkiLandingPad.h"
#include "World/IkkiRaceCourse.h"
#include "World/IkkiTerrainComponent.h"
#include "World/IkkiTrainingTarget.h"
#include "World/IkkiWarpPortal.h"
#include "World/IkkiZoneBoundsComponent.h"
#include "World/IkkiZoneCatalog.h"
#include "World/IkkiZoneLighting.h"
#include "Mobs/IkkiFlyingMob.h"
#include "Mobs/IkkiGroundMob.h"
#include "Mobs/IkkiMobWander.h"
#include "Net/UnrealNetwork.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Math/RandomStream.h"

AIkkiTestArena::AIkkiTestArena()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// En ligne : le serveur crée le terrain et chaque joueur le reçoit, puis le construit lui-même
	// (même calcul partout, rien de lourd ne passe par le réseau).
	bReplicates = true;
	bAlwaysRelevant = true;

	Terrain = CreateDefaultSubobject<UIkkiTerrainComponent>(TEXT("Terrain"));
	Terrain->SetupAttachment(GetRootComponent());

	Pillars = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Pillars"));
	Pillars->SetupAttachment(GetRootComponent());
	Pillars->SetStaticMesh(UIkkiVisualLibrary::GetBasicShape(TEXT("Cube")));
	Pillars->SetCollisionProfileName(TEXT("BlockAll"));

	Bounds = CreateDefaultSubobject<UIkkiZoneBoundsComponent>(TEXT("Bounds"));
	Bounds->SetupAttachment(GetRootComponent());
}

void AIkkiTestArena::BeginPlay()
{
	Super::BeginPlay();

	// Le relief de la zone d'abord : piliers, cibles, anneaux et portails se posent dessus.
	const FIkkiZoneSettings& Zone = IkkiZones::Get(ZoneIndex);
	Terrain->Settings.ApplyZone(Zone);
	Terrain->BuildTerrain();
	UIkkiVisualLibrary::ApplyColor(Pillars, FLinearColor(0.55f, 0.55f, 0.6f));

	Bounds->Build(Terrain->GetHalfSize());
	BuildPillars();
	IkkiZoneLighting::Apply(GetWorld(), Zone);
	SpawnTrainingTargets();
	SpawnPortals();
	SpawnPads();
	GetWorld()->SpawnActor<AIkkiRaceCourse>();
	if (HasAuthority())
	{
		SpawnMobs();
	}
}

void AIkkiTestArena::SpawnMobs()
{
	// Même graine que le relief : les mobs partent des mêmes endroits à chaque visite de la zone.
	FRandomStream Random(IkkiZones::Get(ZoneIndex).Seed + 7);
	const float PlayableHalfSize = Bounds->GetInnerHalfSize();
	// Qui peuple la zone : Data/Peuplement.csv, fiches dans Data/Mobs.csv.
	const UIkkiMobCatalog* Catalog = GetGameInstance()->GetSubsystem<UIkkiMobCatalog>();
	for (const FIkkiMobGroup& Group : Catalog->GetPopulation(ZoneIndex))
	{
		for (int32 PackIndex = 0; PackIndex < Group.Count; ++PackIndex)
		{
			SpawnMobPack(Group, PlayableHalfSize, Random);
		}
	}
}

void AIkkiTestArena::SpawnMobPack(const FIkkiMobGroup& Group, float PlayableHalfSize, FRandomStream& Random)
{
	// Un groupe : un point au hasard dans la zone, ses mobs se baladent autour (Rayon de Peuplement.csv).
	const bool bGround = Group.Mob->Movement == EIkkiMobMovement::Ground;
	const FVector Home = IkkiMobWander::PickSpawnPoint(*Terrain, *Group.Mob, PlayableHalfSize, FIkkiMobRoam(), Random);
	FIkkiMobRoam Roam;
	Roam.Home = FVector2D(Home.X, Home.Y);
	Roam.Radius = Group.Radius;

	TArray<AIkkiMob*> Pack;
	const int32 Size = Random.RandRange(Group.MinSize, Group.MaxSize);
	for (int32 Index = 0; Index < Size; ++Index)
	{
		const FVector Spot = bGround ? IkkiMobWander::PickGroundSpawnPoint(*Terrain, *Group.Mob, PlayableHalfSize, Roam, Random)
			: IkkiMobWander::PickSpawnPoint(*Terrain, *Group.Mob, PlayableHalfSize, Roam, Random);
		const FTransform Transform(FRotator(0.f, Random.FRandRange(0.f, 360.f), 0.f), Spot);
		UClass* MobClass = bGround ? AIkkiGroundMob::StaticClass() : AIkkiFlyingMob::StaticClass();
		AIkkiMob* Mob = GetWorld()->SpawnActorDeferred<AIkkiMob>(MobClass, Transform);
		Mob->Setup(*Group.Mob, Terrain, PlayableHalfSize, Roam, Random.RandHelper(MAX_int32));
		Mob->FinishSpawning(Transform);
		Pack.Add(Mob);
	}
	for (AIkkiMob* Mob : Pack)
	{
		Mob->SetPackMates(Pack);
	}
}

void AIkkiTestArena::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AIkkiTestArena, ZoneIndex);
}

FString AIkkiTestArena::GetZoneName() const
{
	return IkkiZones::Get(ZoneIndex).Name;
}

void AIkkiTestArena::SpawnPortals()
{
	// Places et destinations : Data/Portails.csv (violet vers une zone, doré vers la ville).
	for (const FIkkiPortalSpot& Spot : IkkiZones::GetPortals(ZoneIndex))
	{
		const FVector Location = GetPortalLocation(Spot);
		RemovePillarsNear(Location, AIkkiWarpPortal::Radius * 2.f);

		const FTransform Transform(Spot.GetFacing(), Location);
		AIkkiWarpPortal* Portal = GetWorld()->SpawnActorDeferred<AIkkiWarpPortal>(AIkkiWarpPortal::StaticClass(), Transform);
		Portal->SetDestination(Spot.Destination);
		Portal->FinishSpawning(Transform);
	}
}

void AIkkiTestArena::SpawnPads()
{
	for (const FIkkiPadSpot& Spot : IkkiZones::GetPads(ZoneIndex))
	{
		const float Radius = FVector2D(AIkkiLandingPad::HalfLength, AIkkiLandingPad::HalfWidth).Size();
		const float Top = Terrain->GetMaxHeightAround(Spot.Position.X, Spot.Position.Y, Radius) + PadClearance;
		const FTransform Transform(FRotator(0.f, Spot.Yaw, 0.f), FVector(Spot.Position.X, Spot.Position.Y, Top));

		// Le bloc descend jusque sous le sol, même au coin le plus bas.
		float Lowest = Top;
		for (const FVector2D& Corner : { FVector2D(1.f, 1.f), FVector2D(1.f, -1.f), FVector2D(-1.f, 1.f), FVector2D(-1.f, -1.f) })
		{
			const FVector Foot = Transform.TransformPosition(FVector(Corner.X * AIkkiLandingPad::HalfLength, Corner.Y * AIkkiLandingPad::HalfWidth, 0.f));
			Lowest = FMath::Min(Lowest, Terrain->GetHeightAt(Foot.X, Foot.Y));
		}
		RemovePillarsNear(Transform.GetLocation(), Radius * 2.f);

		AIkkiLandingPad* Pad = GetWorld()->SpawnActorDeferred<AIkkiLandingPad>(AIkkiLandingPad::StaticClass(), Transform);
		Pad->SetDepth(Top - Lowest + PadClearance);
		Pad->FinishSpawning(Transform);
	}
}

FVector AIkkiTestArena::GetPortalLocation(const FIkkiPortalSpot& Spot) const
{
	const float Ground = Terrain->GetMaxHeightAround(Spot.Position.X, Spot.Position.Y, AIkkiWarpPortal::Radius * 1.5f);
	return FVector(Spot.Position.X, Spot.Position.Y, Ground + AIkkiWarpPortal::Radius + PortalClearance);
}

bool AIkkiTestArena::GetArrivalTransform(int32 FromZone, FTransform& OutTransform) const
{
	// Arrivée par un portail : juste devant le portail du retour, cap vers le centre de la zone.
	for (const FIkkiPortalSpot& Spot : IkkiZones::GetPortals(ZoneIndex))
	{
		if (Spot.Destination == FromZone)
		{
			const FRotator Rotation = Spot.GetFacing();
			OutTransform = FTransform(Rotation, GetPortalLocation(Spot) + Rotation.Vector() * PortalArrivalDistance);
			return true;
		}
	}
	return false;
}

float AIkkiTestArena::GetHalfSize() const
{
	return Terrain->GetHalfSize();
}

UIkkiTerrainComponent* AIkkiTestArena::GetTerrain() const
{
	return Terrain;
}

void AIkkiTestArena::SpawnTrainingTargets()
{
	// Quelques cibles devant le point de départ (qui regarde vers +X), à des hauteurs variées.
	static const FVector Locations[] = {
		FVector(30000.f, 0.f, 5000.f),
		FVector(45000.f, -8000.f, 6500.f),
		FVector(45000.f, 9000.f, 3500.f),
		FVector(70000.f, -2000.f, 9000.f),
		FVector(-20000.f, 15000.f, 5000.f),
	};
	for (const FVector& Location : Locations)
	{
		const FVector OnGround = Location + FVector(0.f, 0.f, Terrain->GetHeightAt(Location.X, Location.Y));
		GetWorld()->SpawnActor<AIkkiTrainingTarget>(OnGround, FRotator(0.f, 180.f, 0.f));
	}
}

void AIkkiTestArena::RemovePillarsNear(const FVector& Location, float Radius)
{
	for (int32 Index = Pillars->GetInstanceCount() - 1; Index >= 0; --Index)
	{
		FTransform Transform;
		Pillars->GetInstanceTransform(Index, Transform, true);
		if (FVector::DistSquaredXY(Transform.GetLocation(), Location) <= FMath::Square(Radius))
		{
			Pillars->RemoveInstance(Index);
		}
	}
}

void AIkkiTestArena::BuildPillars()
{
	FRandomStream Random(42);
	const int32 Count = FMath::FloorToInt(PillarAreaHalfSize / PillarSpacing);

	for (int32 X = -Count; X <= Count; ++X)
	{
		for (int32 Y = -Count; Y <= Count; ++Y)
		{
			if (X == 0 && Y == 0)
			{
				continue; // Laisse le point de départ dégagé.
			}

			const float Height = Random.FRandRange(2000.f, 15000.f);
			const float Width = Random.FRandRange(600.f, 1500.f);
			const FVector Jitter(Random.FRandRange(-0.3f, 0.3f) * PillarSpacing, Random.FRandRange(-0.3f, 0.3f) * PillarSpacing, 0.f);
			FVector Location = FVector(X * PillarSpacing, Y * PillarSpacing, 0.f) + Jitter;
			// Pied enfoncé de quelques mètres : il reste planté même sur une pente.
			Location.Z = Terrain->GetHeightAt(Location.X, Location.Y) + Height * 0.5f - PillarSink;

			Pillars->AddInstance(FTransform(FRotator::ZeroRotator, Location, FVector(Width / 100.f, Width / 100.f, Height / 100.f)), true);
		}
	}
}
