#include "Combat/IkkiMine.h"

#include "Combat/IkkiTargetableComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

namespace
{
	/** Une mine regarde autour d'elle quelques fois par seconde : assez pour un avion en boost, qui fait 7 m entre-temps. */
	constexpr float MineCheckInterval = 0.05f;
	/** Taille de la boule (sphère de base de 1 m), pour la voir de loin. */
	constexpr float MineVisualScale = 6.f;
}

AIkkiMine::AIkkiMine()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = MineCheckInterval;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Body = UIkkiVisualLibrary::CreateBlock(this, GetRootComponent(), TEXT("Body"), FVector::ZeroVector, FVector(MineVisualScale), false);
	Body->SetStaticMesh(UIkkiVisualLibrary::GetBasicShape(TEXT("Sphere")));
	Body->SetCastShadow(false);
	SetReplicates(false);
}

void AIkkiMine::Spawn(APawn& Shooter, const FVector& Location, const FIkkiMineSettings& Settings, float Damage, const FIkkiShotSource& Source)
{
	FActorSpawnParameters Params;
	Params.Owner = &Shooter;
	Params.Instigator = &Shooter;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AIkkiMine* Mine = Shooter.GetWorld()->SpawnActor<AIkkiMine>(Location, FRotator::ZeroRotator, Params))
	{
		Mine->Settings = Settings;
		Mine->Damage = Damage;
		Mine->Source = Source;
		UIkkiVisualLibrary::ApplyColor(Mine->Body, FLinearColor(0.8f, 0.05f, 0.02f));
	}
}

void AIkkiMine::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Age += DeltaTime;
	// Sans son poseur (parti du jeu), on ne sait plus qui est un ennemi.
	if (Age >= Settings.Lifetime || !IsValid(GetInstigator()))
	{
		Destroy();
		return;
	}
	if (Age >= Settings.ArmingTime && IsEnemyNear())
	{
		IkkiBlast::Explode(*GetWorld(), GetActorLocation(), { Settings.BlastRadius, Damage, 100.f, GetInstigator(), Source });
		Destroy();
	}
}

bool AIkkiMine::IsEnemyNear() const
{
	TArray<UIkkiTargetableComponent*> Targets;
	UIkkiTargetableComponent::GetAllTargets(GetWorld(), Targets);
	return Targets.ContainsByPredicate([this](const UIkkiTargetableComponent* Target)
	{
		return FVector::DistSquared(Target->GetTargetLocation(), GetActorLocation()) <= FMath::Square(Settings.TriggerRadius)
			&& IkkiBlast::IsEnemy(GetInstigator(), *Target) && !IkkiBlast::IsDodging(*Target);
	});
}
