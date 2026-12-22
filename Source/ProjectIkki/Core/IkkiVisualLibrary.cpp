#include "Core/IkkiVisualLibrary.h"

#include "Components/StaticMeshComponent.h"

#include "Components/MeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

UStaticMesh* UIkkiVisualLibrary::GetBasicShape(const TCHAR* ShapeName)
{
	const FString Path = FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), ShapeName, ShapeName);
	return LoadObject<UStaticMesh>(nullptr, *Path);
}

void UIkkiVisualLibrary::ApplyColor(UMeshComponent* Mesh, const FLinearColor& Color, int32 ElementIndex)
{
	if (!Mesh)
	{
		return;
	}

	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(
		nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!BaseMaterial)
	{
		return;
	}

	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(BaseMaterial, Mesh);
	Material->SetVectorParameterValue(TEXT("Color"), Color);
	Mesh->SetMaterial(ElementIndex, Material);
}

UStaticMeshComponent* UIkkiVisualLibrary::CreateBlock(UObject* Owner, USceneComponent* Parent, const TCHAR* Name,
	const FVector& Location, const FVector& Scale, bool bBlocksCollision)
{
	UStaticMeshComponent* Block = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Block->SetupAttachment(Parent);
	Block->SetStaticMesh(GetBasicShape(TEXT("Cube")));
	Block->SetRelativeLocation(Location);
	Block->SetRelativeScale3D(Scale);
	if (bBlocksCollision)
	{
		Block->SetCollisionProfileName(TEXT("BlockAll"));
	}
	else
	{
		Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	return Block;
}

void UIkkiVisualLibrary::CreatePlaceholderShip(UObject* Owner, USceneComponent* Parent, TArray<TObjectPtr<UStaticMeshComponent>>& OutBlocks)
{
	// Le cube de base fait 100 cm de côté.
	OutBlocks.Add(CreateBlock(Owner, Parent, TEXT("Fuselage"), FVector(0.f, 0.f, 0.f), FVector(3.0f, 0.6f, 0.5f), false));
	OutBlocks.Add(CreateBlock(Owner, Parent, TEXT("Wings"), FVector(-20.f, 0.f, 0.f), FVector(0.9f, 4.5f, 0.08f), false));
	OutBlocks.Add(CreateBlock(Owner, Parent, TEXT("Tailplane"), FVector(-130.f, 0.f, 0.f), FVector(0.5f, 1.6f, 0.06f), false));
	OutBlocks.Add(CreateBlock(Owner, Parent, TEXT("Fin"), FVector(-130.f, 0.f, 45.f), FVector(0.5f, 0.06f, 0.8f), false));
}

void UIkkiVisualLibrary::CreateRing(UObject* Owner, USceneComponent* Parent, float Radius, float Thickness, int32 SegmentCount,
	TArray<TObjectPtr<UStaticMeshComponent>>& OutSegments)
{
	// Chaque bloc est posé le long de la tangente du cercle.
	const float SegmentLength = 2.f * UE_PI * Radius / SegmentCount;
	for (int32 Index = 0; Index < SegmentCount; ++Index)
	{
		const float Angle = 2.f * UE_PI * Index / SegmentCount;
		const FVector Location(0.f, Radius * FMath::Cos(Angle), Radius * FMath::Sin(Angle));
		const FVector Tangent(0.f, -FMath::Sin(Angle), FMath::Cos(Angle));

		const FString Name = FString::Printf(TEXT("Segment%d"), Index);
		UStaticMeshComponent* Segment = CreateBlock(Owner, Parent, *Name, Location,
			FVector(Thickness / 100.f, SegmentLength / 100.f, Thickness / 100.f), false);
		Segment->SetRelativeRotation(FRotationMatrix::MakeFromXY(FVector::ForwardVector, Tangent).Rotator());
		OutSegments.Add(Segment);
	}
}
