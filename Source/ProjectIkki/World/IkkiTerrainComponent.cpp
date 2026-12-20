#include "World/IkkiTerrainComponent.h"

#include "Core/IkkiVisualLibrary.h"

UIkkiTerrainComponent::UIkkiTerrainComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetCollisionProfileName(TEXT("BlockAll"));
	bUseComplexAsSimpleCollision = true;
	bUseAsyncCooking = false; // La collision doit exister tout de suite (piliers, anneaux).
}

float UIkkiTerrainComponent::GetHeightAt(float X, float Y) const
{
	// Décalage propre à la graine : le bruit vaut 0 sur les nœuds entiers, on évite de tomber pile dessus.
	const FVector2D Offset(Settings.Seed * 17.31f + 0.37f, Settings.Seed * 29.17f + 0.71f);
	const FVector2D Point(X, Y);

	const float Noise =
		0.55f * FMath::PerlinNoise2D(Point / Settings.LargeScale + Offset) +
		0.30f * FMath::PerlinNoise2D(Point / Settings.MediumScale + Offset * 1.9f) +
		0.15f * FMath::PerlinNoise2D(Point / Settings.SmallScale + Offset * 3.7f);

	// Sous un seuil : plaine plate (bon pour le rase-mottes). Au-dessus : relief de plus en plus raide.
	const float Shape = FMath::Clamp((Noise + Settings.FlatAmount) / 0.75f, 0.f, 1.f);
	const float Height = Settings.MaxHeight * Shape * Shape;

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

void UIkkiTerrainComponent::BuildTerrain()
{
	const int32 Count = FMath::Clamp(Settings.Resolution, 3, 513);
	const float Step = Settings.Size / (Count - 1);
	const float Half = GetHalfSize();

	TArray<FVector> Vertices;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<int32> Triangles;
	Vertices.Reserve(Count * Count);
	Normals.Reserve(Count * Count);
	UVs.Reserve(Count * Count);
	Triangles.Reserve((Count - 1) * (Count - 1) * 6);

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

	for (int32 Row = 0; Row < Count - 1; ++Row)
	{
		for (int32 Column = 0; Column < Count - 1; ++Column)
		{
			const int32 A = Row * Count + Column;
			const int32 B = A + 1;
			const int32 C = A + Count;
			const int32 D = C + 1;
			// Ordre qui fait regarder les faces vers le haut.
			Triangles.Append({ A, C, B, B, C, D });
		}
	}

	CreateMeshSection(0, Vertices, Triangles, Normals, UVs, TArray<FColor>(), TArray<FProcMeshTangent>(), true);
	UIkkiVisualLibrary::ApplyColor(this, FLinearColor(0.18f, 0.32f, 0.16f));
}
