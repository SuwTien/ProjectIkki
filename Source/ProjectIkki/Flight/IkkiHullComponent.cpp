#include "Flight/IkkiHullComponent.h"

#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Flight/IkkiHullCatalog.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiHull, Log, All);

namespace
{
	/** Couleur de base des matériaux glTF importés : multiplie la texture. */
	const FName HullTintParameter(TEXT("BaseColorFactor"));
	/** Au moins ça : un modèle centré trop bas ne doit pas entrer dans le sol. En cm. */
	constexpr float HullMinBellyDepth = 40.f;
}

UIkkiHullComponent::UIkkiHullComponent()
{
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void UIkkiHullComponent::SetHull(FName HullId, const FLinearColor& Tint)
{
	if (HullId == ShownHull && Tint == ShownTint)
	{
		return; // L'équipement est réappliqué à chaque changement d'inventaire : ne rien recharger.
	}
	ShownHull = HullId;
	ShownTint = Tint;

	const FIkkiHullDefinition* Hull = FindDefinition(HullId);
	UStaticMesh* Model = Hull ? Hull->Mesh.LoadSynchronous() : nullptr;
	EmptyOverrideMaterials(); // Les matériaux teintés du modèle d'avant.
	SetStaticMesh(Model);
	ApplyTint(Tint);
	if (Model)
	{
		const FVector Size = Model->GetBoundingBox().GetSize();
		const float ModelLength = FMath::Max(Size.X, Size.Y);
		SetRelativeScale3D(FVector(Hull->Length > 0.f && ModelLength > 0.f ? Hull->Length / ModelLength : 1.f));
	}
	UE_LOG(LogIkkiHull, Log, TEXT("Coque %s : %s"), *HullId.ToString(), Model ? *Model->GetPathName() : TEXT("silhouette en blocs"));
	RefreshPlaceholder();
	OnHullChanged.Broadcast();
}

const FIkkiHullDefinition* UIkkiHullComponent::FindDefinition(FName HullId) const
{
	const UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	const UIkkiHullCatalog* Catalog = GameInstance ? GameInstance->GetSubsystem<UIkkiHullCatalog>() : nullptr;
	return Catalog ? Catalog->Find(HullId) : nullptr;
}

const FIkkiHullDefinition* UIkkiHullComponent::GetShownDefinition() const
{
	return GetStaticMesh() ? FindDefinition(ShownHull) : nullptr;
}

float UIkkiHullComponent::GetBellyDepth() const
{
	const UStaticMesh* Model = GetStaticMesh();
	const float Depth = Model ? static_cast<float>(-Model->GetBoundingBox().Min.Z * GetRelativeScale3D().Z) : 0.f;
	return FMath::Max(Depth, HullMinBellyDepth);
}

void UIkkiHullComponent::ApplyTint(const FLinearColor& Tint)
{
	if (Tint == FLinearColor::White)
	{
		return;
	}
	for (int32 Index = 0; Index < GetNumMaterials(); ++Index)
	{
		if (UMaterialInstanceDynamic* Material = CreateDynamicMaterialInstance(Index))
		{
			Material->SetVectorParameterValue(HullTintParameter, Tint);
		}
	}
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
