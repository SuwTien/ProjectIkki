#include "Combat/IkkiMobShot.h"

#include "Combat/IkkiMobShotReceiverComponent.h"
#include "Mobs/IkkiMobAttackComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/World.h"
#include "Flight/IkkiRollComponent.h"
#include "Skills/IkkiSkillComponent.h"
#include "GameFramework/Pawn.h"

namespace
{
	/** Taille de la boule (cube de base 100 cm), bien visible de loin. */
	constexpr float MobShotVisualScale = 3.f;
	/** Un tonneau à moins de cette distance fait décrocher un missile de mob, en cm. */
	constexpr float MobMissileLoseDistance = 3000.f;
	/** Missile de mob : fuseau allongé (cube de base 100 cm). */
	const FVector MobMissileVisualScale(4.f, 1.2f, 1.2f);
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
	Shot->TurnRate = Attack.TurnRate;
	Shot->ShotId = InShotId;
	Shot->Source = InSource;
	Shot->Victim = InVictim;
	Shot->InitialLifeSpan = FMath::Max(0.5f, Attack.GetShotLifetime());
	Shot->FinishSpawning(Transform);
	Shot->ApplyLook(Attack.Type);
}

void AIkkiMobShot::BeginPlay()
{
	Super::BeginPlay();
	UIkkiVisualLibrary::ApplyColor(Ball, FLinearColor(1.f, 0.35f, 0.05f));
}

void AIkkiMobShot::ApplyLook(EIkkiMobAttackType Type)
{
	if (Type == EIkkiMobAttackType::Missile)
	{
		Ball->SetRelativeScale3D(MobMissileVisualScale);
		UIkkiVisualLibrary::ApplyColor(Ball, FLinearColor(1.f, 0.9f, 0.2f));
		return;
	}
	const AActor* Mob = Source.IsValid() ? Source->GetOwner() : nullptr;
	if (Type == EIkkiMobAttackType::Kamikaze && Mob)
	{
		// Le mob lui-même qui fonce : on recopie sa silhouette (ses blocs), et il touche plus large s'il est gros.
		HitRadius *= FMath::Max(1.f, Mob->GetActorScale3D().X);
		CopyLookOf(*Mob);
	}
}

void AIkkiMobShot::CopyLookOf(const AActor& Mob)
{
	Ball->SetVisibility(false);
	TInlineComponentArray<UStaticMeshComponent*> MobBlocks(&Mob);
	for (const UStaticMeshComponent* Block : MobBlocks)
	{
		UStaticMeshComponent* Copy = NewObject<UStaticMeshComponent>(this);
		Copy->SetStaticMesh(Block->GetStaticMesh());
		Copy->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Copy->SetupAttachment(GetRootComponent());
		Copy->SetRelativeTransform(Block->GetComponentTransform().GetRelativeTransform(Mob.GetActorTransform()));
		for (int32 Index = 0; Index < Block->GetNumMaterials(); ++Index)
		{
			Copy->SetMaterial(Index, Block->GetMaterial(Index));
		}
		Copy->RegisterComponent();
	}
	SetActorScale3D(Mob.GetActorScale3D());
}

void AIkkiMobShot::Steer(float DeltaSeconds)
{
	const APawn* Pawn = Victim.Get();
	if (TurnRate <= 0.f || bLost || !Pawn || Pawn->IsHidden())
	{
		return;
	}
	const FVector ToVictim = Pawn->GetActorLocation() - GetActorLocation();
	const UIkkiRollComponent* Roll = Pawn->FindComponentByClass<UIkkiRollComponent>();
	if (Roll && Roll->IsRolling() && ToVictim.SizeSquared() < FMath::Square(MobMissileLoseDistance))
	{
		bLost = true; // Tonneau au dernier moment : le missile file tout droit.
		return;
	}
	const float Speed = Velocity.Size();
	const FVector Current = Velocity.GetSafeNormal();
	const FVector Wanted = ToVictim.GetSafeNormal();
	const float Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(Current, Wanted), -1.f, 1.f));
	const float MaxStep = FMath::DegreesToRadians(TurnRate) * DeltaSeconds;
	const FVector NewDirection = Angle <= MaxStep ? Wanted : FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(Current, Wanted), MaxStep / Angle).RotateVector(Current);
	Velocity = NewDirection * Speed;
	SetActorRotation(Velocity.Rotation());
}

void AIkkiMobShot::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Steer(DeltaSeconds);
	const FVector From = GetActorLocation();
	const FVector To = From + Velocity * DeltaSeconds;

	// Le relief et le décor arrêtent les tirs (et un kamikaze qui rate s'écrase au lieu de traverser le sol).
	FHitResult Ground;
	if (GetWorld()->LineTraceSingleByObjectType(Ground, From, To, FCollisionObjectQueryParams(ECC_WorldStatic)))
	{
		Destroy();
		return;
	}
	SetActorLocation(To);

	if (HitsVictim())
	{
		if (UIkkiMobShotReceiverComponent* Receiver = Victim->FindComponentByClass<UIkkiMobShotReceiverComponent>())
		{
			Receiver->ReportHit(Source.Get(), ShotId);
		}
		Destroy();
	}
}

bool AIkkiMobShot::HitsVictim()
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
	// Tonneau au bon moment : un missile (ou un kamikaze) passe. Contre une boule il ne sert à rien : l'évasion ou un virage (Ced).
	const UIkkiRollComponent* Roll = Pawn->FindComponentByClass<UIkkiRollComponent>();
	if (TurnRate > 0.f && Roll && Roll->IsRolling())
	{
		return false;
	}
	// Évasion : un seul tirage par tir, au moment où il arrive.
	if (!bEvasionRolled)
	{
		bEvasionRolled = true;
		bEvaded = FMath::FRand() < UIkkiSkillComponent::GetBuffStats(Pawn).EvasionChance;
	}
	return !bEvaded;
}
