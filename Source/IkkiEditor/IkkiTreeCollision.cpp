#include "IkkiTreeCollision.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FoliageType_InstancedStaticMesh.h"
#include "InstancedFoliageActor.h"
#include "PhysicsEngine/BodySetup.h"

int32 UIkkiTreeCollision::SetTrunk(UObject* WorldContext, UFoliageType_InstancedStaticMesh* Tree, const TArray<FVector>& Points, float Radius)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	UStaticMesh* Mesh = Tree ? Tree->GetStaticMesh() : nullptr;
	if (!World || !Mesh)
	{
		return 0;
	}

	Mesh->Modify();
	if (!Mesh->GetBodySetup())
	{
		Mesh->CreateBodySetup();
	}
	UBodySetup* Body = Mesh->GetBodySetup();
	Body->Modify();
	Body->RemoveSimpleCollision();
	for (int32 i = 1; i < Points.Num(); ++i)
	{
		const FVector Along = Points[i] - Points[i - 1];
		FKSphylElem Capsule;
		Capsule.Center = (Points[i] + Points[i - 1]) * 0.5;
		Capsule.Rotation = FRotationMatrix::MakeFromZ(Along).Rotator();
		Capsule.Radius = Radius;
		Capsule.Length = Along.Size();
		Body->AggGeom.SphylElems.Add(Capsule);
	}
	// Jamais les triangles du modèle : sinon le feuillage arrêterait certains tirs.
	Body->CollisionTraceFlag = CTF_UseSimpleAsComplex;
	Body->InvalidatePhysicsData();
	Body->CreatePhysicsMeshes();
	Mesh->SetCustomizedCollision(true);
	Mesh->MarkPackageDirty();

	// InvisibleWall arrête tout sauf les tests de visibilité (hauteur affichée, clics).
	const FName Profile = Points.Num() > 1 ? FName(TEXT("InvisibleWall")) : FName(TEXT("NoCollision"));
	Tree->Modify();
	Tree->BodyInstance.SetCollisionProfileName(Profile);

	int32 Count = 0;
	for (TActorIterator<AInstancedFoliageActor> It(World); It; ++It)
	{
		TInlineComponentArray<UInstancedStaticMeshComponent*> Groups(*It);
		for (UInstancedStaticMeshComponent* Group : Groups)
		{
			if (Group->GetStaticMesh() == Mesh)
			{
				Group->Modify();
				Group->SetCollisionProfileName(Profile);
				Group->RecreatePhysicsState();
				Count += Group->GetInstanceCount();
			}
		}
	}
	return Count;
}
