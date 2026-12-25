#include "Network/IkkiWarpComponent.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Town/IkkiTown.h"
#include "UI/Kit/SIkkiLoadingScreen.h"
#include "World/IkkiTestArena.h"
#include "World/IkkiZoneCatalog.h"
#include "EngineUtils.h"

namespace
{
	const TCHAR* const WarpGameMap = TEXT("/Engine/Maps/Entry");

	/** Petit délai pour que l'écran de chargement s'affiche avant que le jeu ne se fige pendant le chargement. */
	constexpr float LoadingScreenDelay = 0.1f;

	/** Écran de chargement affiché, par fenêtre de jeu (plusieurs fenêtres en test dans l'éditeur). */
	TMap<TWeakObjectPtr<UGameViewportClient>, TSharedPtr<SWidget>> WarpLoadingScreens;
}

UIkkiWarpComponent::UIkkiWarpComponent()
{
	SetIsReplicatedByDefault(true);
}

void UIkkiWarpComponent::BeginPlay()
{
	Super::BeginPlay();

	// Nouveau contrôleur = nouvelle map chargée : le voyage est fini.
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	if (Controller && Controller->IsLocalController())
	{
		HideLoading();
	}
}

void UIkkiWarpComponent::RequestWarp(int32 Destination)
{
	ShowLoading(FText::FromString(FString::Printf(TEXT("Chargement : %s"), *IkkiZones::GetDestinationName(Destination))));
	if (Destination == IkkiZones::Menu)
	{
		// Page d'accueil, pour changer de personnage. En ligne, on quitte la partie.
		PendingUrl = WarpGameMap;
		bPendingServerTravel = false;
	}
	else if (GetNetMode() == NM_Standalone)
	{
		PendingUrl = MakeZoneUrl(TEXT("solo"), Destination);
		bPendingServerTravel = false;
	}
	else if (GetOwner()->HasAuthority())
	{
		PendingUrl = MakeZoneUrl(TEXT("listen"), Destination);
		bPendingServerTravel = true;
	}
	else
	{
		ServerRequestWarp(Destination);
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(TravelTimer, this, &UIkkiWarpComponent::TravelNow, LoadingScreenDelay, false);
}

void UIkkiWarpComponent::ServerRequestWarp_Implementation(int32 Destination)
{
	// Un joueur a passé un portail : le serveur emmène tout le groupe (zone ou ville).
	if (!GetWorld()->IsInSeamlessTravel())
	{
		GetWorld()->ServerTravel(MakeZoneUrl(TEXT("listen"), FMath::Clamp(Destination, IkkiZones::Town, IkkiZones::GetCount() - 1)));
	}
}

FString UIkkiWarpComponent::MakeZoneUrl(const TCHAR* Mode, int32 Destination) const
{
	return FString::Printf(TEXT("%s?%s?zone=%d?from=%d"), WarpGameMap, Mode, Destination, GetCurrentZone(GetWorld()));
}

int32 UIkkiWarpComponent::GetCurrentZone(const UWorld* World)
{
	if (!World)
	{
		return IkkiZones::NoZone;
	}
	if (TActorIterator<AIkkiTown>(World))
	{
		return IkkiZones::Town;
	}
	TActorIterator<AIkkiTestArena> Arena(World);
	return Arena ? Arena->GetZone() : IkkiZones::NoZone;
}

void UIkkiWarpComponent::TravelNow()
{
	if (bPendingServerTravel)
	{
		GetWorld()->ServerTravel(PendingUrl);
		return;
	}
	const int32 OptionsStart = PendingUrl.Find(TEXT("?"));
	const FString Map = OptionsStart == INDEX_NONE ? PendingUrl : PendingUrl.Left(OptionsStart);
	const FString Options = OptionsStart == INDEX_NONE ? FString() : PendingUrl.Mid(OptionsStart + 1);
	UGameplayStatics::OpenLevel(this, FName(*Map), true, Options);
}

void UIkkiWarpComponent::ShowLoading(const FText& Text)
{
	if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		HideLoading();
		const TSharedRef<SWidget> Screen = SNew(SIkkiLoadingScreen).Text(Text);
		Viewport->AddViewportWidgetContent(Screen, 100);
		WarpLoadingScreens.Add(Viewport, Screen);
	}
}

void UIkkiWarpComponent::HideLoading()
{
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	TSharedPtr<SWidget> Screen;
	if (Viewport && WarpLoadingScreens.RemoveAndCopyValue(Viewport, Screen) && Screen.IsValid())
	{
		Viewport->RemoveViewportWidgetContent(Screen.ToSharedRef());
	}
}
