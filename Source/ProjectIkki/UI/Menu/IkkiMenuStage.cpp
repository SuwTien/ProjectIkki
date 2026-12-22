#include "UI/Menu/IkkiMenuStage.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Characters/IkkiLookComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "World/IkkiCharacterPreview.h"

namespace
{
	/** Vue sur le terrain depuis le ciel. */
	const FVector StageCameraLocation(-60000.f, -20000.f, 30000.f);
	const FRotator StageCameraRotation(-12.f, 15.f, 0.f);

	/** Distance à la caméra, en cm : le personnage remplit à peu près la moitié de la hauteur de l'écran. */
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

void UIkkiMenuStage::ShowCharacter(FName LookId)
{
	if (AIkkiCharacterPreview* Existing = Shown.Get())
	{
		Existing->GetLook()->SetLookId(LookId);
		return;
	}
	const ACameraActor* View = Camera.Get();
	if (!View)
	{
		return;
	}
	// Debout devant la caméra, tourné vers elle.
	const FRotator ViewRotation = View->GetActorRotation();
	const FTransform Spot(FRotator(0.f, ViewRotation.Yaw + 180.f, 0.f), View->GetActorLocation() + ViewRotation.Vector() * StageCharacterDistance);
	AIkkiCharacterPreview* Preview = View->GetWorld()->SpawnActorDeferred<AIkkiCharacterPreview>(AIkkiCharacterPreview::StaticClass(), Spot,
		nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Preview->GetLook()->SetLookId(LookId);
	Preview->FinishSpawning(Spot);
	Shown = Preview;
}

void UIkkiMenuStage::Clear()
{
	if (AIkkiCharacterPreview* Preview = Shown.Get())
	{
		Preview->Destroy();
	}
	Shown.Reset();
}
