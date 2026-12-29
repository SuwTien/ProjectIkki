#include "IkkiMapBuilder.h"

#include "Engine/World.h"
#include "Landscape.h"
#include "LandscapeInfo.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiMapBuilder, Log, All);

ALandscape* UIkkiMapBuilder::CreateLandscape(UObject* WorldContext, const FString& HeightFile, int32 Count, float Side, float ScaleZ, UMaterialInterface* Material)
{
	constexpr int32 SectionsPerComponent = 2;
	constexpr int32 QuadsPerSection = 63;

	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	TArray<uint8> Bytes;
	if (!World || !FFileHelper::LoadFileToArray(Bytes, *HeightFile) || Bytes.Num() != Count * Count * int32(sizeof(uint16))
		|| (Count - 1) % (SectionsPerComponent * QuadsPerSection) != 0)
	{
		UE_LOG(LogIkkiMapBuilder, Error, TEXT("Relief illisible ou de mauvaise taille : %s"), *HeightFile);
		return nullptr;
	}
	TArray<uint16> Heights;
	Heights.SetNumUninitialized(Count * Count);
	FMemory::Memcpy(Heights.GetData(), Bytes.GetData(), Bytes.Num());

	const float Step = Side / (Count - 1);
	const FTransform Transform(FRotator::ZeroRotator, FVector(-Side * 0.5f, -Side * 0.5f, 0.f), FVector(Step, Step, ScaleZ));
	ALandscape* Landscape = World->SpawnActor<ALandscape>(ALandscape::StaticClass(), Transform);
	Landscape->SetActorTransform(Transform);
	Landscape->LandscapeMaterial = Material;

	TMap<FGuid, TArray<uint16>> HeightData;
	HeightData.Add(FGuid(), MoveTemp(Heights));
	TMap<FGuid, TArray<FLandscapeImportLayerInfo>> PaintLayers;
	PaintLayers.Add(FGuid(), TArray<FLandscapeImportLayerInfo>());
	Landscape->Import(FGuid::NewGuid(), 0, 0, Count - 1, Count - 1, SectionsPerComponent, QuadsPerSection,
		HeightData, TEXT(""), PaintLayers, ELandscapeImportAlphamapType::Additive, TArrayView<const FLandscapeLayer>());

	Landscape->BodyInstance.SetCollisionProfileName(TEXT("BlockAll"));
	Landscape->GetLandscapeInfo()->UpdateLayerInfoMap(Landscape);
	Landscape->PostEditChange();
	return Landscape;
}
