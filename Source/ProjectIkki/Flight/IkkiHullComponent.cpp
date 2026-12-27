#include "Flight/IkkiHullComponent.h"

#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Flight/IkkiHullCatalog.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiHull, Log, All);

UIkkiHullComponent::UIkkiHullComponent()
{
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void UIkkiHullComponent::SetAircraftClass(TCHAR AircraftClass)
{
	if (AircraftClass == ShownClass)
	{
		return; // L'équipement est réappliqué à chaque changement d'inventaire : ne rien recharger.
	}
	ShownClass = AircraftClass;

	const UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	const UIkkiHullCatalog* Catalog = GameInstance ? GameInstance->GetSubsystem<UIkkiHullCatalog>() : nullptr;
	const FIkkiHullDefinition* Hull = Catalog ? Catalog->Find(AircraftClass) : nullptr;
	UStaticMesh* Model = Hull ? Hull->Mesh.LoadSynchronous() : nullptr;
	SetStaticMesh(Model);
	if (Model)
	{
		const FVector Size = Model->GetBoundingBox().GetSize();
		const float ModelLength = FMath::Max(Size.X, Size.Y);
		SetRelativeScale3D(FVector(Hull->Length > 0.f && ModelLength > 0.f ? Hull->Length / ModelLength : 1.f));
	}
	UE_LOG(LogIkkiHull, Log, TEXT("Coque %c : %s"), AircraftClass ? AircraftClass : TEXT('-'), Model ? *Model->GetPathName() : TEXT("silhouette en blocs"));
	RefreshPlaceholder();
}

void UIkkiHullComponent::SetPlaceholder(const TArray<TObjectPtr<UStaticMeshComponent>>& Blocks)
{
	PlaceholderBlocks = Blocks;
	RefreshPlaceholder();
}

void UIkkiHullComponent::RefreshPlaceholder()
{
	for (UStaticMeshComponent* Block : PlaceholderBlocks)
	{
		Block->SetHiddenInGame(GetStaticMesh() != nullptr);
	}
}
