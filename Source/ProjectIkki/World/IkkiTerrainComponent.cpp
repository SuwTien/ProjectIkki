#include "World/IkkiTerrainComponent.h"

#include "Core/IkkiVisualLibrary.h"
#include "Data/IkkiZoneSettings.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Hash/CityHash.h"
#include "LandscapeProxy.h"
#include "World/IkkiSea.h"

namespace
{
	/** Bandes de couleur du sol : une section du maillage (et un matériau) par bande. */
	enum ETerrainBand : int32 { TerrainBandLow, TerrainBandSlope, TerrainBandHigh, TerrainBandCount };
}

void FIkkiTerrainSettings::ApplyZone(const FIkkiZoneSettings& Zone)
{
	Size = Zone.Size;
	Seed = Zone.Seed;
	MaxHeight = Zone.MaxHeight;
	// Mêmes proportions qu'avant entre grandes collines, moyennes et petites bosses.
	LargeScale = Zone.HillSize;
	MediumScale = Zone.HillSize * 0.42f;
	SmallScale = Zone.HillSize * 0.13f;
	FlatAmount = Zone.FlatAmount;
	Terraces = Zone.Terraces;
	CliffWidth = Zone.CliffWidth;
	LowColor = Zone.LowColor;
	SlopeColor = Zone.SlopeColor;
	HighColor = Zone.HighColor;
	SlopeLevel = Zone.SlopeLevel;
	HighLevel = Zone.HighLevel;
}

UIkkiTerrainComponent::UIkkiTerrainComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetCollisionProfileName(TEXT("BlockAll"));
	bUseComplexAsSimpleCollision = true;
	bUseAsyncCooking = false; // La collision doit exister tout de suite (piliers, anneaux).
}

void UIkkiTerrainComponent::UseLevelGround()
{
	bUseLevelGround = true;
	LevelGround.Reset();
	for (TActorIterator<ALandscapeProxy> It(GetWorld()); It; ++It)
	{
		LevelGround.Add(*It);
	}
	if (TActorIterator<AIkkiSea> Sea(GetWorld()); Sea)
	{
		LevelSeaHeight = Sea->GetActorLocation().Z;
	}
}

float UIkkiTerrainComponent::GetLevelHeightAt(float X, float Y) const
{
	float Height = LevelSeaHeight;
	for (const TWeakObjectPtr<ALandscapeProxy>& Ground : LevelGround)
	{
		if (Ground.IsValid())
		{
			if (const TOptional<float> Found = Ground->GetHeightAtLocation(FVector(X, Y, 0.f)))
			{
				Height = FMath::Max(Height, Found.GetValue());
			}
		}
	}
	return Height > -BIG_NUMBER ? Height : 0.f; // Ni sol ni mer ici.
}

float UIkkiTerrainComponent::GetHeightAt(float X, float Y) const
{
	if (bUseLevelGround)
	{
		return GetLevelHeightAt(X, Y);
	}

	// Décalage propre à la graine : le bruit vaut 0 sur les nœuds entiers, on évite de tomber pile dessus.
	const FVector2D Offset(Settings.Seed * 17.31f + 0.37f, Settings.Seed * 29.17f + 0.71f);
	const FVector2D Point(X, Y);

	const float Noise =
		0.55f * FMath::PerlinNoise2D(Point / Settings.LargeScale + Offset) +
		0.30f * FMath::PerlinNoise2D(Point / Settings.MediumScale + Offset * 1.9f) +
		0.15f * FMath::PerlinNoise2D(Point / Settings.SmallScale + Offset * 3.7f);

	// Sous un seuil : plaine plate (bon pour le rase-mottes). Au-dessus : relief de plus en plus raide.
	const float Shape = FMath::Clamp((Noise + Settings.FlatAmount) / 0.75f, 0.f, 1.f);
	float Height = Settings.MaxHeight * Shape * Shape;

	// Plateaux : chaque marche est plate, puis monte d'un coup (falaise) sur sa dernière part.
	if (Settings.Terraces > 0)
	{
		const float StepHeight = Settings.MaxHeight / Settings.Terraces;
		const float Steps = Height / StepHeight;
		const float Floor = FMath::FloorToFloat(Steps);
		const float Cliff = FMath::Clamp(Settings.CliffWidth, 0.02f, 1.f);
		const float Rise = FMath::SmoothStep(1.f - Cliff, 1.f, Steps - Floor);
		Height = (Floor + Rise) * StepHeight;
	}

	// Le point de départ reste plat.
	const float Distance = FMath::Sqrt(X * X + Y * Y);
	const float Blend = FMath::SmoothStep(Settings.SpawnFlatRadius, Settings.SpawnFlatRadius + Settings.SpawnFlatBlend, Distance);
	return Height * Blend;
}

float UIkkiTerrainComponent::GetMaxHeightAround(float X, float Y, float Radius) const
{
	float Highest = GetHeightAt(X, Y);
	for (int32 Index = 0; Index < 16; ++Index)
	{
		const float Angle = Index * (2.f * PI / 16.f);
		for (const float Distance : { Radius * 0.5f, Radius })
		{
			Highest = FMath::Max(Highest, GetHeightAt(X + Distance * FMath::Cos(Angle), Y + Distance * FMath::Sin(Angle)));
		}
	}
	return Highest;
}

FVector UIkkiTerrainComponent::GetNormalAt(float X, float Y, float Step) const
{
	const float DX = GetHeightAt(X + Step, Y) - GetHeightAt(X - Step, Y);
	const float DY = GetHeightAt(X, Y + Step) - GetHeightAt(X, Y - Step);
	return FVector(-DX, -DY, 2.f * Step).GetSafeNormal();
}

void UIkkiTerrainComponent::GetMeshId(FString& OutMeshId)
{
	uint64 Hash = 0;
	for (int32 Index = 0; Index < GetNumSections(); ++Index)
	{
		const FProcMeshSection& Section = *GetProcMeshSection(Index);
		for (const FProcMeshVertex& Vertex : Section.ProcVertexBuffer)
		{
			Hash = CityHash64WithSeed(reinterpret_cast<const char*>(&Vertex.Position), sizeof(Vertex.Position), Hash);
		}
		Hash = CityHash64WithSeed(reinterpret_cast<const char*>(Section.ProcIndexBuffer.GetData()),
			Section.ProcIndexBuffer.Num() * Section.ProcIndexBuffer.GetTypeSize(), Hash);
	}
	OutMeshId = FString::Printf(TEXT("IkkiTerrain_%016llx"), Hash);
}

void UIkkiTerrainComponent::BuildTerrain()
{
	const int32 Count = FMath::Clamp(Settings.Resolution, 3, 513);
	const float Step = Settings.Size / (Count - 1);
	const float Half = GetHalfSize();

	TArray<FVector> Vertices;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	Vertices.Reserve(Count * Count);
	Normals.Reserve(Count * Count);
	UVs.Reserve(Count * Count);

	for (int32 Row = 0; Row < Count; ++Row)
	{
		for (int32 Column = 0; Column < Count; ++Column)
		{
			const float X = -Half + Column * Step;
			const float Y = -Half + Row * Step;
			Vertices.Add(FVector(X, Y, GetHeightAt(X, Y)));
			Normals.Add(GetNormalAt(X, Y, Step));
			UVs.Add(FVector2D(Column, Row));
		}
	}

	// Chaque carré de la grille va dans la bande de sa hauteur moyenne (bas, pentes, sommets).
	TArray<int32> BandTriangles[TerrainBandCount];
	const float SlopeHeight = Settings.MaxHeight * Settings.SlopeLevel;
	const float HighHeight = Settings.MaxHeight * Settings.HighLevel;
	for (int32 Row = 0; Row < Count - 1; ++Row)
	{
		for (int32 Column = 0; Column < Count - 1; ++Column)
		{
			const int32 A = Row * Count + Column;
			const int32 B = A + 1;
			const int32 C = A + Count;
			const int32 D = C + 1;
			const float Average = (Vertices[A].Z + Vertices[B].Z + Vertices[C].Z + Vertices[D].Z) * 0.25f;
			const int32 Band = Average >= HighHeight ? TerrainBandHigh : (Average >= SlopeHeight ? TerrainBandSlope : TerrainBandLow);
			// Ordre qui fait regarder les faces vers le haut.
			BandTriangles[Band].Append({ A, C, B, B, C, D });
		}
	}

	const FLinearColor BandColors[TerrainBandCount] = { Settings.LowColor, Settings.SlopeColor, Settings.HighColor };
	for (int32 Band = 0; Band < TerrainBandCount; ++Band)
	{
		// Une bande vide garde quand même sa section (les numéros de section restent fixes).
		CreateMeshSection(Band, Vertices, BandTriangles[Band], Normals, UVs, TArray<FColor>(), TArray<FProcMeshTangent>(), true);
		UIkkiVisualLibrary::ApplyColor(this, BandColors[Band], Band);
	}
}
