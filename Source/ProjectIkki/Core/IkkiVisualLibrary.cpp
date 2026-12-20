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

void UIkkiVisualLibrary::ApplyColor(UMeshComponent* Mesh, const FLinearColor& Color)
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
	Mesh->SetMaterial(0, Material);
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
