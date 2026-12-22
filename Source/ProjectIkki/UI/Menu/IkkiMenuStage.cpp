#include "UI/Menu/IkkiMenuStage.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Characters/IkkiLookComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "World/IkkiCharacterPreview.h"
#include "World/IkkiShipPreview.h"

namespace
{
	/** Vue sur le terrain depuis le ciel. */
	const FVector StageCameraLocation(-60000.f, -20000.f, 30000.f);
	const FRotator StageCameraRotation(-12.f, 15.f, 0.f);

	/** Distances à la caméra, en cm : le personnage remplit à peu près la moitié de la hauteur de l'écran. */
	constexpr float StageShipDistance = 1400.f;
	constexpr float StageCharacterDistance = 300.f;
}

void UIkkiMenuStage::Open(APlayerController* Controller)
{
	ACameraActor* View = Controller->GetWorld()->SpawnActor<ACameraActor>(StageCameraLocation, StageCameraRotation);
	if (!View)
	{
		return;
	}
	View->GetCameraComponent()->SetConstraintAspectRatio(false); // Pas de bandes noires.
	Camera = View;
	Controller->bAutoManageActiveCameraTarget = false;
	Controller->SetViewTarget(View);
}

FTransform UIkkiMenuStage::GetSpot(const ACameraActor& View, float Distance, float Yaw)
{
	const FRotator Rotation = View.GetActorRotation();
	return FTransform(FRotator(0.f, Rotation.Yaw + Yaw, 0.f), View.GetActorLocation() + Rotation.Vector() * Distance);
}

void UIkkiMenuStage::ShowShip()
{
	const ACameraActor* View = Camera.Get();
	if (Cast<AIkkiShipPreview>(Shown.Get()) || !View)
	{
		return;
	}
	Clear();
	const FTransform Spot = GetSpot(*View, StageShipDistance, 150.f);
	Shown = View->GetWorld()->SpawnActor<AIkkiShipPreview>(Spot.GetLocation(), Spot.Rotator());
}

void UIkkiMenuStage::ShowCharacter(FName LookId)
{
	if (AIkkiCharacterPreview* Existing = Cast<AIkkiCharacterPreview>(Shown.Get()))
	{
		Existing->GetLook()->SetLookId(LookId);
		return;
	}
	const ACameraActor* View = Camera.Get();
	if (!View)
	{
		return;
	}
	Clear();
	const FTransform Spot = GetSpot(*View, StageCharacterDistance, 180.f);
	AIkkiCharacterPreview* Preview = View->GetWorld()->SpawnActorDeferred<AIkkiCharacterPreview>(AIkkiCharacterPreview::StaticClass(), Spot,
		nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Preview->GetLook()->SetLookId(LookId);
	Preview->FinishSpawning(Spot);
	Shown = Preview;
}

void UIkkiMenuStage::Clear()
{
	if (AActor* Actor = Shown.Get())
	{
		Actor->Destroy();
	}
	Shown.Reset();
}
