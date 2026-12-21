#include "Combat/IkkiMobShot.h"

#include "Combat/IkkiMobShotReceiverComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/World.h"
#include "Flight/IkkiRollComponent.h"
#include "GameFramework/Pawn.h"

namespace
{
	/** Taille de la boule (cube de base 100 cm), bien visible de loin. */
	constexpr float MobShotVisualScale = 3.f;
}

AIkkiMobShot::AIkkiMobShot()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Ball = UIkkiVisualLibrary::CreateBlock(this, GetRootComponent(), TEXT("Ball"), FVector::ZeroVector, FVector(MobShotVisualScale), false);
	if (UStaticMesh* Sphere = UIkkiVisualLibrary::GetBasicShape(TEXT("Sphere")))
	{
		Ball->SetStaticMesh(Sphere);
	}
	SetReplicates(false);
}

void AIkkiMobShot::Launch(UWorld* World, const FVector& Start, const FVector& InVelocity, const FIkkiMobAttack& Attack,
	UIkkiMobAttackComponent* InSource, int32 InShotId, APawn* InVictim)
{
	if (!World)
	{
		return;
	}
	const FTransform Transform(InVelocity.Rotation(), Start);
	AIkkiMobShot* Shot = World->SpawnActorDeferred<AIkkiMobShot>(AIkkiMobShot::StaticClass(), Transform);
	Shot->Velocity = InVelocity;
	Shot->HitRadius = Attack.HitRadius;
	Shot->ShotId = InShotId;
	Shot->Source = InSource;
	Shot->Victim = InVictim;
	Shot->InitialLifeSpan = FMath::Max(0.5f, Attack.GetShotLifetime());
	Shot->FinishSpawning(Transform);
}

void AIkkiMobShot::BeginPlay()
{
	Super::BeginPlay();
	UIkkiVisualLibrary::ApplyColor(Ball, FLinearColor(1.f, 0.35f, 0.05f));
}

void AIkkiMobShot::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	SetActorLocation(GetActorLocation() + Velocity * DeltaSeconds);

	if (HitsVictim())
	{
		if (UIkkiMobShotReceiverComponent* Receiver = Victim->FindComponentByClass<UIkkiMobShotReceiverComponent>())
		{
			Receiver->ReportHit(Source.Get(), ShotId);
		}
		Destroy();
	}
}

bool AIkkiMobShot::HitsVictim() const
{
	const APawn* Pawn = Victim.Get();
	if (!Pawn || !Pawn->IsLocallyControlled() || Pawn->IsHidden())
	{
		return false;
	}
	if (FVector::DistSquared(GetActorLocation(), Pawn->GetActorLocation()) > FMath::Square(HitRadius))
	{
		return false;
	}
	// Tonneau au bon moment : la boule passe (ce que le joueur voit sur son écran fait foi).
	const UIkkiRollComponent* Roll = Pawn->FindComponentByClass<UIkkiRollComponent>();
	return !(Roll && Roll->IsRolling());
}
