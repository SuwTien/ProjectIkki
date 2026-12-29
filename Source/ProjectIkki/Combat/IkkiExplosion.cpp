#include "Combat/IkkiExplosion.h"

#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/World.h"

namespace
{
	/** Durée de la boule de feu, en s. */
	constexpr float ExplosionDuration = 0.4f;
	/** Taille de la boule par rapport au rayon des dégâts : plus petite, pour ne pas cacher la cible. */
	constexpr float ExplosionVisualFactor = 0.6f;
	/** Rayon de la sphère de base du moteur, en cm. */
	constexpr float ExplosionSphereRadius = 50.f;
}

AIkkiExplosion::AIkkiExplosion()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Ball = UIkkiVisualLibrary::CreateBlock(this, GetRootComponent(), TEXT("Ball"), FVector::ZeroVector, FVector(0.01f), false);
	Ball->SetStaticMesh(UIkkiVisualLibrary::GetBasicShape(TEXT("Sphere")));
	Ball->SetCastShadow(false);
	SetReplicates(false);
}

void AIkkiExplosion::Show(UWorld& World, const FVector& Center, float Radius)
{
	if (World.GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (AIkkiExplosion* Explosion = World.SpawnActor<AIkkiExplosion>(Center, FRotator::ZeroRotator))
	{
		Explosion->FullRadius = Radius * ExplosionVisualFactor;
		UIkkiVisualLibrary::ApplyColor(Explosion->Ball, FLinearColor(1.f, 0.45f, 0.05f));
	}
}

void AIkkiExplosion::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Age += DeltaTime;
	if (Age >= ExplosionDuration)
	{
		Destroy();
		return;
	}
	// Gonfle vite, puis se referme : 0, 1, 0.
	const float Size = FMath::Sin(UE_PI * FMath::Sqrt(Age / ExplosionDuration));
	Ball->SetRelativeScale3D(FVector(FMath::Max(0.01f, Size * FullRadius / ExplosionSphereRadius)));
}
