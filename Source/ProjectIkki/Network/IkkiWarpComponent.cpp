#include "Network/IkkiWarpComponent.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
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
	if (Destination == IkkiZones::Town)
	{
		// Pour l'instant la ville = le menu (hangar). En ligne, on quitte la partie.
		ShowLoading(FText::FromString(TEXT("Retour en ville...")));
		PendingUrl = WarpGameMap;
		bPendingServerTravel = false;
	}
	else if (GetNetMode() == NM_Standalone)
	{
		ShowLoading(FText::FromString(FString::Printf(TEXT("Chargement : %s"), *IkkiZones::Get(Destination).Name)));
		PendingUrl = FString::Printf(TEXT("%s?solo?zone=%d?from=%d"), WarpGameMap, Destination, GetCurrentZone());
		bPendingServerTravel = false;
	}
	else if (GetOwner()->HasAuthority())
	{
		ShowLoading(FText::FromString(FString::Printf(TEXT("Chargement : %s"), *IkkiZones::Get(Destination).Name)));
		PendingUrl = FString::Printf(TEXT("%s?listen?zone=%d?from=%d"), WarpGameMap, Destination, GetCurrentZone());
		bPendingServerTravel = true;
	}
	else
	{
		ShowLoading(FText::FromString(FString::Printf(TEXT("Chargement : %s"), *IkkiZones::Get(Destination).Name)));
		ServerRequestWarp(Destination);
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(TravelTimer, this, &UIkkiWarpComponent::TravelNow, LoadingScreenDelay, false);
}

void UIkkiWarpComponent::ServerRequestWarp_Implementation(int32 Destination)
{
	// Un joueur a passé un portail : le serveur emmène tout le groupe.
	if (Destination != IkkiZones::Town && !GetWorld()->IsInSeamlessTravel())
	{
		GetWorld()->ServerTravel(FString::Printf(TEXT("%s?listen?zone=%d?from=%d"), WarpGameMap,
			FMath::Clamp(Destination, 0, IkkiZones::GetCount() - 1), GetCurrentZone()));
	}
}

int32 UIkkiWarpComponent::GetCurrentZone() const
{
	TActorIterator<AIkkiTestArena> Arena(GetWorld());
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
