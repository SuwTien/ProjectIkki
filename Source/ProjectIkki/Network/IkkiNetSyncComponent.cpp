#include "Network/IkkiNetSyncComponent.h"

#include "Components/SceneComponent.h"
#include "Core/IkkiNetLibrary.h"
#include "Engine/World.h"
#include "Flight/IkkiFlightComponent.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

namespace
{
	/** Nombre d'états gardés pour glisser entre eux (une demi-seconde à 30 envois par seconde). */
	constexpr int32 MaxSnapshots = 16;
	/** Virage plus grand entre deux états (1/30 s) : une volte-face, montrée d'un coup. En radians. */
	constexpr float NetFlipAngle = UE_HALF_PI;
}

UIkkiNetSyncComponent::UIkkiNetSyncComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UIkkiNetSyncComponent::SetVisualRoot(USceneComponent* InVisualRoot)
{
	VisualRoot = InVisualRoot;
}

void UIkkiNetSyncComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UIkkiNetSyncComponent, ReplicatedState, COND_SkipOwner);
}

void UIkkiNetSyncComponent::BeginPlay()
{
	Super::BeginPlay();

	// Envoyer l'état seulement après que le vol a déplacé l'avion pour cette image.
	if (UActorComponent* Flight = GetOwner()->FindComponentByClass<UIkkiFlightComponent>())
	{
		AddTickPrerequisiteComponent(Flight);
	}
	LastSentLocation = GetOwner()->GetActorLocation();
}

void UIkkiNetSyncComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (GetNetMode() == NM_Standalone)
	{
		return; // Partie seule : rien à envoyer ni à recevoir.
	}

	if (IkkiNet::IsLocallySimulated(GetOwner()))
	{
		SendState(DeltaTime);
	}
	else
	{
		ApplyInterpolated();
	}
}

void UIkkiNetSyncComponent::SendState(float DeltaTime)
{
	SendAccumulator += DeltaTime;
	const float Interval = 1.f / FMath::Max(1.f, Settings.SendRate);
	if (SendAccumulator < Interval)
	{
		return;
	}

	const FIkkiNetState State = CaptureState();
	LastSentLocation = State.Location;
	SendAccumulator = FMath::Fmod(SendAccumulator, Interval);

	if (GetOwner()->HasAuthority())
	{
		ReplicatedState = State; // Hôte : il est déjà le serveur, il publie directement.
	}
	else
	{
		ServerReceiveState(State);
	}
}

FIkkiNetState UIkkiNetSyncComponent::CaptureState() const
{
	const AActor* Owner = GetOwner();
	const float Elapsed = FMath::Max(SendAccumulator, KINDA_SMALL_NUMBER);

	FIkkiNetState State;
	State.Time = GetWorld()->GetTimeSeconds();
	State.Location = Owner->GetActorLocation();
	State.Velocity = (Owner->GetActorLocation() - LastSentLocation) / Elapsed;
	State.Rotation = Owner->GetActorRotation();
	const FRotator Tilt = VisualRoot.IsValid() ? VisualRoot->GetRelativeRotation() : FRotator::ZeroRotator;
	State.VisualRoll = Tilt.Roll;
	State.VisualPitch = Tilt.Pitch;
	State.VisualYaw = Tilt.Yaw;
	return State;
}

void UIkkiNetSyncComponent::ServerReceiveState_Implementation(const FIkkiNetState& State)
{
	// Le serveur relaie aux autres joueurs, et affiche lui-même cet avion en douceur (cas de l'hôte).
	// Plus tard : vérifier ici que le déplacement est possible (anti-triche).
	ReplicatedState = State;
	PushSnapshot(State);
}

void UIkkiNetSyncComponent::OnRep_ReplicatedState()
{
	PushSnapshot(ReplicatedState);
}

void UIkkiNetSyncComponent::PushSnapshot(const FIkkiNetState& State)
{
	if (Snapshots.Num() > 0 && State.Time <= Snapshots.Last().Time)
	{
		return; // Paquet en retard ou en double : déjà dépassé.
	}

	// L'horloge du pilote et la nôtre ne sont pas réglées pareil : on suit l'écart le plus court observé,
	// en le laissant remonter doucement si le chemin réseau s'allonge.
	const float Offset = GetWorld()->GetTimeSeconds() - State.Time;
	if (!bHasClockOffset || Offset < ClockOffset)
	{
		ClockOffset = Offset;
		bHasClockOffset = true;
	}
	else
	{
		ClockOffset = FMath::Lerp(ClockOffset, Offset, 0.02f);
	}

	Snapshots.Add(State);
	if (Snapshots.Num() > MaxSnapshots)
	{
		Snapshots.RemoveAt(0);
	}
}

void UIkkiNetSyncComponent::ApplyInterpolated()
{
	if (Snapshots.Num() == 0)
	{
		return;
	}

	// Moment affiché, sur l'horloge du pilote : un peu dans le passé, pour avoir un état de chaque côté.
	const float RenderTime = GetWorld()->GetTimeSeconds() - ClockOffset - Settings.InterpolationDelay;

	FVector Location;
	FQuat Rotation;
	float VisualRoll;
	float VisualPitch;
	float VisualYaw;

	const FIkkiNetState& Latest = Snapshots.Last();
	if (RenderTime >= Latest.Time)
	{
		// Rien de plus récent : on prolonge la trajectoire un court instant.
		const float Ahead = FMath::Min(RenderTime - Latest.Time, Settings.MaxExtrapolation);
		Location = Latest.Location + Latest.Velocity * Ahead;
		Rotation = Latest.Rotation.Quaternion();
		VisualRoll = Latest.VisualRoll;
		VisualPitch = Latest.VisualPitch;
		VisualYaw = Latest.VisualYaw;
	}
	else if (RenderTime <= Snapshots[0].Time)
	{
		Location = Snapshots[0].Location;
		Rotation = Snapshots[0].Rotation.Quaternion();
		VisualRoll = Snapshots[0].VisualRoll;
		VisualPitch = Snapshots[0].VisualPitch;
		VisualYaw = Snapshots[0].VisualYaw;
	}
	else
	{
		int32 Next = 1;
		while (Snapshots[Next].Time < RenderTime)
		{
			++Next;
		}
		const FIkkiNetState& A = Snapshots[Next - 1];
		const FIkkiNetState& B = Snapshots[Next];
		const bool bTeleport = FVector::DistSquared(A.Location, B.Location) > FMath::Square(Settings.SnapDistance);
		const float Alpha = bTeleport ? 1.f : (RenderTime - A.Time) / FMath::Max(B.Time - A.Time, KINDA_SMALL_NUMBER);

		Location = FMath::Lerp(FVector(A.Location), FVector(B.Location), Alpha);
		const FQuat From = A.Rotation.Quaternion();
		const FQuat To = B.Rotation.Quaternion();
		Rotation = From.AngularDistance(To) > NetFlipAngle ? To : FQuat::Slerp(From, To, Alpha);
		VisualRoll = A.VisualRoll + FMath::FindDeltaAngleDegrees(A.VisualRoll, B.VisualRoll) * Alpha; // tonneau : passe par 180
		VisualPitch = FMath::Lerp(A.VisualPitch, B.VisualPitch, Alpha);
		VisualYaw = FMath::Lerp(A.VisualYaw, B.VisualYaw, Alpha);
	}

	GetOwner()->SetActorLocationAndRotation(Location, Rotation);
	if (USceneComponent* Visual = VisualRoot.Get())
	{
		Visual->SetRelativeRotation(FRotator(VisualPitch, VisualYaw, VisualRoll));
	}
}
