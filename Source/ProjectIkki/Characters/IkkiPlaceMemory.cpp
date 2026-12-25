#include "Characters/IkkiPlaceMemory.h"

#include "Characters/IkkiCharacterRoster.h"
#include "Characters/IkkiPlaceSave.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Flight/IkkiFlightComponent.h"
#include "Flight/IkkiRecoveryComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Network/IkkiWarpComponent.h"
#include "World/IkkiTerrainComponent.h"
#include "World/IkkiTestArena.h"
#include "World/IkkiZoneCatalog.h"

namespace
{
	/** Hauteur minimale au-dessus du relief en reprenant, en cm (si Zones.csv a changé entre-temps). */
	constexpr float ResumeGroundClearance = 500.f;

	/** En ville : le sol doit être à moins de cette distance sous le personnage, en cm. */
	constexpr float ResumeFloorSearch = 500.f;

	/** La caméra suit avec du retard : sans cela, elle traverserait toute la zone pour rejoindre l'avion. */
	void SnapCamera(const APawn* Pawn)
	{
		if (USpringArmComponent* Arm = Pawn->FindComponentByClass<USpringArmComponent>())
		{
			const bool bLocationLag = Arm->bEnableCameraLag;
			const bool bRotationLag = Arm->bEnableCameraRotationLag;
			Arm->bEnableCameraLag = false;
			Arm->bEnableCameraRotationLag = false;
			static_cast<UActorComponent*>(Arm)->TickComponent(0.f, LEVELTICK_All, nullptr);
			Arm->bEnableCameraLag = bLocationLag;
			Arm->bEnableCameraRotationLag = bRotationLag;
		}
	}
}

void UIkkiPlaceMemory::Remember(const APlayerController* Controller) const
{
	const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	const int32 Zone = UIkkiWarpComponent::GetCurrentZone(Controller ? Controller->GetWorld() : nullptr);
	if (!Pawn || Zone == IkkiZones::NoZone)
	{
		return;
	}
	const UIkkiRecoveryComponent* Recovery = Pawn->FindComponentByClass<UIkkiRecoveryComponent>();
	if (Recovery && Recovery->IsDowned())
	{
		return;
	}

	UIkkiPlaceSave* Place = NewObject<UIkkiPlaceSave>();
	Place->Zone = Zone;
	Place->Location = Pawn->GetActorLocation();
	// Avion : le cap du nez, juste même sur le dos. En ville : là où le joueur regarde.
	Place->Yaw = Recovery ? Pawn->GetActorForwardVector().Rotation().Yaw : Controller->GetControlRotation().Yaw;
	GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->StoreSave(Place, IkkiCharacterSaves::Place);
}

int32 UIkkiPlaceMemory::PrepareResume()
{
	const UIkkiPlaceSave* Place = GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->LoadSave<UIkkiPlaceSave>(IkkiCharacterSaves::Place);
	// Une zone retirée de Zones.csv depuis : retour en ville.
	bResumePending = Place && Place->Zone >= IkkiZones::Town && Place->Zone < IkkiZones::GetCount();
	return bResumePending ? Place->Zone : IkkiZones::Town;
}

void UIkkiPlaceMemory::Resume(APlayerController* Controller)
{
	APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	if (!bResumePending || !Pawn || !Controller->IsLocalController())
	{
		return;
	}
	bResumePending = false;

	const UIkkiPlaceSave* Place = GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->LoadSave<UIkkiPlaceSave>(IkkiCharacterSaves::Place);
	if (Place && Place->Zone == UIkkiWarpComponent::GetCurrentZone(Controller->GetWorld()) && PlacePawn(Pawn, *Place))
	{
		Controller->SetControlRotation(FRotator(0.f, Place->Yaw, 0.f));
		SnapCamera(Pawn);
	}
}

bool UIkkiPlaceMemory::PlacePawn(APawn* Pawn, const UIkkiPlaceSave& Place)
{
	const FRotator Heading(0.f, Place.Yaw, 0.f);
	FVector Location = Place.Location;

	if (UIkkiFlightComponent* Flight = Pawn->FindComponentByClass<UIkkiFlightComponent>())
	{
		TActorIterator<AIkkiTestArena> Arena(Pawn->GetWorld());
		if (Arena)
		{
			Location.Z = FMath::Max<double>(Location.Z, Arena->GetTerrain()->GetHeightAt(Location.X, Location.Y) + ResumeGroundClearance);
		}
		// TeleportTo décale un peu l'avion s'il touche le décor, et refuse s'il n'y a pas de place.
		if (!Pawn->TeleportTo(Location, Heading))
		{
			return false;
		}
		Flight->ResetState(Pawn->GetActorLocation(), Place.Yaw);
		return true;
	}

	FHitResult Floor;
	const bool bHasFloor = Pawn->GetWorld()->LineTraceSingleByChannel(Floor, Location, Location - FVector(0.f, 0.f, ResumeFloorSearch),
		ECC_WorldStatic, FCollisionQueryParams(NAME_None, false, Pawn));
	return bHasFloor && Pawn->TeleportTo(Location, Heading);
}
