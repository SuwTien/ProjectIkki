#include "Flight/IkkiRecoveryComponent.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "Core/IkkiNetLibrary.h"
#include "Combat/IkkiHealthComponent.h"
#include "Flight/IkkiFlightComponent.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "World/IkkiTestArena.h"

UIkkiRecoveryComponent::UIkkiRecoveryComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UIkkiRecoveryComponent::BeginPlay()
{
	Super::BeginPlay();

	Flight = GetOwner()->FindComponentByClass<UIkkiFlightComponent>();

	if (GetOwner()->HasAuthority())
	{
		if (UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>())
		{
			Health->OnDeath.AddUObject(this, &UIkkiRecoveryComponent::HandleDeath);
		}
	}

	SpawnPoint = GetOwner()->GetActorLocation();
	SpawnPoint.Z = FMath::Max(SpawnPoint.Z, SpawnAltitude);
	GetOwner()->SetActorLocation(SpawnPoint);
	LastLocation = SpawnPoint;
}

void UIkkiRecoveryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Seule la machine qui pilote cet avion le fait réapparaître (la position suit ensuite par le réseau).
	if (!IkkiNet::IsLocallySimulated(GetOwner()) || bDowned)
	{
		return;
	}

	// En ligne, le terrain peut arriver après l'avion : on le cherche jusqu'à le trouver.
	if (ZoneHalfSize <= 0.f)
	{
		TActorIterator<AIkkiTestArena> Arena(GetWorld());
		ZoneHalfSize = Arena ? Arena->GetHalfSize() : 0.f;
	}

	const FVector Location = GetOwner()->GetActorLocation();
	if (IsOutOfBounds(Location) || IsStuck(Location, DeltaTime))
	{
		Respawn();
		return;
	}
	LastLocation = Location;
}

bool UIkkiRecoveryComponent::IsOutOfBounds(const FVector& Location) const
{
	if (Location.Z < MinAltitude || Location.Z > MaxAltitude)
	{
		return true;
	}
	return ZoneHalfSize > 0.f && (FMath::Abs(Location.X) > ZoneHalfSize || FMath::Abs(Location.Y) > ZoneHalfSize);
}

bool UIkkiRecoveryComponent::IsStuck(const FVector& Location, float DeltaTime)
{
	const UIkkiFlightComponent* FlightComponent = Flight.Get();
	if (!FlightComponent || DeltaTime <= 0.f)
	{
		return false;
	}

	// Bloqué : on avance de moins de 20 % de ce que la vitesse devrait donner.
	const float Expected = FMath::Abs(FlightComponent->GetSpeed()) * DeltaTime;
	const float Moved = FVector::Dist(Location, LastLocation);
	StuckTime = (Moved < 0.2f * Expected) ? StuckTime + DeltaTime : 0.f;
	return StuckTime > StuckDelay;
}

void UIkkiRecoveryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UIkkiRecoveryComponent, bDowned);
}

void UIkkiRecoveryComponent::HandleDeath(AActor* DeadActor)
{
	bDowned = true;
	ApplyDowned();
	GetOwner()->ForceNetUpdate();
	GetWorld()->GetTimerManager().SetTimer(DownedTimer, this, &UIkkiRecoveryComponent::FinishDowned, RespawnDelay, false);
}

void UIkkiRecoveryComponent::FinishDowned()
{
	if (UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>())
	{
		Health->ResetHealth();
	}
	bDowned = false;
	ApplyDowned();
	GetOwner()->ForceNetUpdate();
	ClientRespawn();
}

void UIkkiRecoveryComponent::ApplyDowned()
{
	GetOwner()->SetActorHiddenInGame(bDowned);
	GetOwner()->SetActorEnableCollision(!bDowned);
	if (bDowned)
	{
		DownedEndTime = GetWorld()->GetTimeSeconds() + RespawnDelay;
	}
	// Chez le pilote : l'avion abattu ne vole plus jusqu'à la réapparition.
	if (IkkiNet::IsLocallySimulated(GetOwner()))
	{
		if (UIkkiFlightComponent* FlightComponent = Flight.Get())
		{
			FlightComponent->SetComponentTickEnabled(!bDowned);
		}
	}
}

float UIkkiRecoveryComponent::GetRespawnTimeLeft() const
{
	return bDowned ? FMath::Max(0.f, static_cast<float>(DownedEndTime - GetWorld()->GetTimeSeconds())) : 0.f;
}

void UIkkiRecoveryComponent::ClientRespawn_Implementation()
{
	Respawn();
}

void UIkkiRecoveryComponent::Respawn()
{
	StuckTime = 0.f;
	LastLocation = SpawnPoint;

	if (UIkkiFlightComponent* FlightComponent = Flight.Get())
	{
		// Tourné vers le centre de la zone, ou vers +X si l'on part du centre.
		const FVector2D ToCenter(-SpawnPoint.X, -SpawnPoint.Y);
		const float Yaw = ToCenter.IsNearlyZero() ? 0.f : FMath::RadiansToDegrees(FMath::Atan2(ToCenter.Y, ToCenter.X));
		FlightComponent->ResetState(SpawnPoint, Yaw);
	}
}
