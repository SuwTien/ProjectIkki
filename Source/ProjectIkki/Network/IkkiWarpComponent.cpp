#include "Network/IkkiWarpComponent.h"

#include "Core/IkkiPlayerController.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Network/IkkiWarpVoteComponent.h"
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
	if (TravelTimer.IsValid())
	{
		return; // Déjà en route.
	}
	if (Destination == IkkiZones::Menu)
	{
		// Page d'accueil, pour changer de personnage. En ligne, on quitte la partie.
		PendingUrl = WarpGameMap;
	}
	else if (GetNetMode() == NM_Standalone)
	{
		PendingUrl = MakeZoneUrl(GetWorld(), TEXT("solo"), Destination);
	}
	else
	{
		ServerRequestWarp(Destination); // Chez l'hôte, exécuté directement.
		return;
	}

	ShowLoading(Destination);
	GetWorld()->GetTimerManager().SetTimer(TravelTimer, this, &UIkkiWarpComponent::TravelNow, LoadingScreenDelay, false);
}

void UIkkiWarpComponent::ServerRequestWarp_Implementation(int32 Destination)
{
	const AGameModeBase* GameMode = GetWorld()->GetAuthGameMode();
	APlayerController* Player = Cast<APlayerController>(GetOwner());
	UIkkiWarpVoteComponent* Vote = GameMode ? GameMode->FindComponentByClass<UIkkiWarpVoteComponent>() : nullptr;
	if (Vote && Player && Destination >= IkkiZones::Town && Destination < IkkiZones::GetCount())
	{
		Vote->Request(*Player, Destination);
	}
}

void UIkkiWarpComponent::ServerAnswerWarp_Implementation(bool bAccepted)
{
	const AGameModeBase* GameMode = GetWorld()->GetAuthGameMode();
	APlayerController* Player = Cast<APlayerController>(GetOwner());
	UIkkiWarpVoteComponent* Vote = GameMode ? GameMode->FindComponentByClass<UIkkiWarpVoteComponent>() : nullptr;
	if (Vote && Player)
	{
		Vote->Answer(*Player, bAccepted);
	}
}

void UIkkiWarpComponent::ClientAskWarp_Implementation(const FString& RequesterName, int32 Destination)
{
	if (AIkkiPlayerController* Controller = Cast<AIkkiPlayerController>(GetOwner()))
	{
		Controller->OpenQuestion(FText::FromString(TEXT("VOYAGE DU GROUPE")),
			FText::FromString(FString::Printf(TEXT("%s veut partir : %s.\nAcceptez-vous ?"), *RequesterName, *IkkiZones::GetDestinationName(Destination))),
			[WeakThis = TWeakObjectPtr<UIkkiWarpComponent>(this)](bool bAccepted)
			{
				if (UIkkiWarpComponent* Self = WeakThis.Get())
				{
					Self->ServerAnswerWarp(bAccepted);
				}
			});
	}
}

void UIkkiWarpComponent::ClientEndVote_Implementation(const FString& Reason, float Duration)
{
	if (AIkkiPlayerController* Controller = Cast<AIkkiPlayerController>(GetOwner()))
	{
		Controller->CancelQuestion();
	}
	ClientShowMessage_Implementation(Reason, Duration);
}

void UIkkiWarpComponent::ShowMessageTo(const APawn* Pawn, const FString& Text, float Duration)
{
	const AController* Controller = Pawn ? Pawn->GetController() : nullptr;
	if (UIkkiWarpComponent* Messages = Controller ? Controller->FindComponentByClass<UIkkiWarpComponent>() : nullptr)
	{
		Messages->ClientShowMessage(Text, Duration);
	}
}

void UIkkiWarpComponent::ClientShowMessage_Implementation(const FString& Text, float Duration)
{
	Message = Text;
	MessageEndTime = GetWorld()->GetTimeSeconds() + Duration;
}

FString UIkkiWarpComponent::GetRecentMessage() const
{
	return GetWorld() && GetWorld()->GetTimeSeconds() < MessageEndTime ? Message : FString();
}

void UIkkiWarpComponent::NotifyGroupTravel(const FString& Url)
{
	const int32 OptionsStart = Url.Find(TEXT("?"));
	const FString Options = OptionsStart == INDEX_NONE ? FString() : Url.Mid(OptionsStart);
	if (UGameplayStatics::HasOption(Options, TEXT("zone")))
	{
		ShowLoading(UGameplayStatics::GetIntOption(Options, TEXT("zone"), IkkiZones::Town));
	}
}

FString UIkkiWarpComponent::MakeZoneUrl(const UWorld* World, const TCHAR* Mode, int32 Destination)
{
	return FString::Printf(TEXT("%s?%s?zone=%d?from=%d"), WarpGameMap, Mode, Destination, GetCurrentZone(World));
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
	const int32 OptionsStart = PendingUrl.Find(TEXT("?"));
	const FString Map = OptionsStart == INDEX_NONE ? PendingUrl : PendingUrl.Left(OptionsStart);
	const FString Options = OptionsStart == INDEX_NONE ? FString() : PendingUrl.Mid(OptionsStart + 1);
	UGameplayStatics::OpenLevel(this, FName(*Map), true, Options);
}

void UIkkiWarpComponent::ShowLoading(int32 Destination)
{
	if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		HideLoading();
		const FString Text = FString::Printf(TEXT("Chargement : %s"), *IkkiZones::GetDestinationName(Destination));
		const TSharedRef<SWidget> Screen = SNew(SIkkiLoadingScreen).Text(FText::FromString(Text));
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
