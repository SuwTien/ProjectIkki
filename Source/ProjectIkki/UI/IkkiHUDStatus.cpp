#include "UI/IkkiHUD.h"
#include "Flight/IkkiRecoveryComponent.h"

#include "Engine/Canvas.h"
#include "Flight/IkkiBoostComponent.h"
#include "Flight/IkkiFlightComponent.h"
#include "Flight/IkkiGroundSkimComponent.h"
#include "Flight/IkkiHorizonComponent.h"
#include "Flight/IkkiRollComponent.h"
#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiMissileLauncherComponent.h"
#include "Formation/IkkiFormationFlightComponent.h"
#include "GameFramework/Pawn.h"
#include "Data/IkkiItemDefinition.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiInventory.h"
#include "Inventory/IkkiLoadoutComponent.h"
#include "Inventory/IkkiLootReceiverComponent.h"
#include "Network/IkkiWarpComponent.h"
#include "GameFramework/PlayerController.h"
#include "Progression/IkkiXpReceiverComponent.h"
#include "UI/IkkiHUDColors.h"
#include "World/IkkiRaceCourse.h"
#include "World/IkkiTestArena.h"
#include "EngineUtils.h"

// Textes d'état, jauges et panneau de course.

void AIkkiHUD::DrawStatusTexts(const APawn& ViewedPawn, const UIkkiFlightComponent& Flight)
{
	static const TCHAR* ThrottleNames[] = { TEXT("lente"), TEXT("normale"), TEXT("rapide") };
	const FString SpeedText = FString::Printf(TEXT("Vitesse : %d km/h (%s)"),
		FMath::RoundToInt(Flight.GetSpeed() * 0.036f),
		ThrottleNames[static_cast<int32>(Flight.GetThrottle())]);
	DrawText(SpeedText, FLinearColor::White, 40.f, 40.f, nullptr, 1.5f);

	const UIkkiFormationFlightComponent* FormationFlight = ViewedPawn.FindComponentByClass<UIkkiFormationFlightComponent>();
	if (FormationFlight && FormationFlight->IsFollowing())
	{
		DrawText(TEXT("Accroch\u00E9 au chef : la souris vise (G : se d\u00E9crocher)"), IkkiHudColors::Green, 40.f, 75.f, nullptr, 1.2f);
	}
	else if (const UIkkiHorizonComponent* Horizon = ViewedPawn.FindComponentByClass<UIkkiHorizonComponent>())
	{
		const FString Mode = Horizon->IsAutoHorizon() ? TEXT("Horizon automatique (X)") : TEXT("Mode libre (X) - R maintenu : vue arriere et remise a plat");
		DrawText(Mode, FLinearColor::White, 40.f, 75.f, nullptr, 1.2f);
	}

	if (const UIkkiRollComponent* Roll = ViewedPawn.FindComponentByClass<UIkkiRollComponent>())
	{
		const float Left = Roll->GetCooldownLeft();
		const FString RollText = Left > 0.f
			? FString::Printf(TEXT("Tonneau (double Q/D) : recharge %.1f s"), Left)
			: FString(TEXT("Tonneau (double Q/D) : pret"));
		DrawText(RollText, FLinearColor::White, 40.f, 105.f, nullptr, 1.2f);
	}

	if (const UIkkiGroundSkimComponent* Skim = ViewedPawn.FindComponentByClass<UIkkiGroundSkimComponent>())
	{
		const float Bonus = Skim->GetSpeedBonus();
		if (Bonus > 0.f)
		{
			const FString SkimText = FString::Printf(TEXT("Rase-mottes : +%d km/h"), FMath::RoundToInt(Bonus * 0.036f));
			DrawText(SkimText, IkkiHudColors::Yellow, 40.f, 135.f, nullptr, 1.2f);
		}
	}

	if (const UIkkiMissileLauncherComponent* Launcher = ViewedPawn.FindComponentByClass<UIkkiMissileLauncherComponent>())
	{
		const float Left = Launcher->GetCooldownLeft();
		const FString MissileText = Left > 0.f
			? FString::Printf(TEXT("Missile (clic droit) : recharge %.1f s"), Left)
			: FString(TEXT("Missile (clic droit) : pret"));
		DrawText(MissileText, FLinearColor::White, 40.f, 165.f, nullptr, 1.2f);
	}

	DrawBoostGauge(ViewedPawn, 200.f);

	// Vie de son propre avion (utile en ligne : les autres joueurs peuvent tirer).
	if (const UIkkiHealthComponent* Health = ViewedPawn.FindComponentByClass<UIkkiHealthComponent>())
	{
		const FString HealthText = FString::Printf(TEXT("Vie : %d / %d"), FMath::RoundToInt(Health->GetHealth()), FMath::RoundToInt(Health->MaxHealth));
		DrawText(HealthText, Health->GetHealthRatio() < 0.3f ? IkkiHudColors::Red : FLinearColor::White, 40.f, 255.f, nullptr, 1.2f);
	}

	// Zone actuelle (changée par les portails).
	if (const AIkkiTestArena* Arena = TActorIterator<AIkkiTestArena>(GetWorld()) ? *TActorIterator<AIkkiTestArena>(GetWorld()) : nullptr)
	{
		DrawText(FString::Printf(TEXT("Zone : %s"), *Arena->GetZoneName()), FLinearColor::White, 40.f, 285.f, nullptr, 1.2f);
	}

	// Classe de l'avion (choisie au hangar) : seuls les objets de cette classe ont un effet.
	const UIkkiLoadoutComponent* Loadout = ViewedPawn.FindComponentByClass<UIkkiLoadoutComponent>();
	if (Loadout && Loadout->GetAircraftClass() != 0)
	{
		DrawText(FString::Printf(TEXT("Avion : %s  niveau %d"), *IkkiAircraftClass::GetName(Loadout->GetAircraftClass()), Loadout->GetClassLevel()), FLinearColor::White, 40.f, 315.f, nullptr, 1.2f);
	}

	// Crédits du joueur, et dernier butin ramassé.
	if (const UIkkiInventory* Inventory = GetGameInstance()->GetSubsystem<UIkkiInventory>())
	{
		DrawText(FString::Printf(TEXT("Cr\u00E9dits : %d"), Inventory->GetCredits()), FLinearColor::White, 40.f, 345.f, nullptr, 1.2f);
	}
	const UIkkiLootReceiverComponent* Receiver = ViewedPawn.FindComponentByClass<UIkkiLootReceiverComponent>();
	const FString LootMessage = Receiver ? Receiver->GetRecentMessage() : FString();
	if (!LootMessage.IsEmpty())
	{
		DrawText(LootMessage, IkkiHudColors::Yellow, 40.f, 375.f, nullptr, 1.3f);
	}
	// Expérience gagnée ; un niveau gagné s'affiche en grand en haut de l'écran.
	const UIkkiXpReceiverComponent* XpReceiver = ViewedPawn.FindComponentByClass<UIkkiXpReceiverComponent>();
	const FString XpMessage = XpReceiver ? XpReceiver->GetRecentMessage() : FString();
	if (XpReceiver && XpReceiver->IsLevelUpMessage())
	{
		float Width = 0.f, Height = 0.f;
		GetTextSize(XpMessage, Width, Height, nullptr, 3.f);
		DrawText(XpMessage, IkkiHudColors::Yellow, (Canvas->ClipX - Width) * 0.5f, Canvas->ClipY * 0.2f, nullptr, 3.f);
	}
	else if (!XpMessage.IsEmpty())
	{
		DrawText(XpMessage, FLinearColor(0.6f, 0.85f, 1.f), 40.f, 405.f, nullptr, 1.2f);
	}

	// Abattu : compte à rebours au centre de l'écran.
	const UIkkiRecoveryComponent* Recovery = ViewedPawn.FindComponentByClass<UIkkiRecoveryComponent>();
	if (Recovery && Recovery->IsDowned())
	{
		// Gros « GAME OVER » bien centré, clin d’œil aux vieux jeux (Ced), et le compte à rebours dessous.
		const FString Title = TEXT("GAME OVER");
		const FString Countdown = FString::Printf(TEXT("R\u00E9apparition dans %d s"), FMath::CeilToInt(Recovery->GetRespawnTimeLeft()));
		float TitleWidth = 0.f, TitleHeight = 0.f, CountWidth = 0.f, CountHeight = 0.f;
		GetTextSize(Title, TitleWidth, TitleHeight, nullptr, 5.f);
		GetTextSize(Countdown, CountWidth, CountHeight, nullptr, 2.f);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.35f), 0.f, ScreenCenter.Y - TitleHeight - 20.f, Canvas->ClipX, TitleHeight + CountHeight + 40.f);
		DrawText(Title, IkkiHudColors::Red, ScreenCenter.X - TitleWidth * 0.5f, ScreenCenter.Y - TitleHeight - 10.f, nullptr, 5.f);
		DrawText(Countdown, IkkiHudColors::Light, ScreenCenter.X - CountWidth * 0.5f, ScreenCenter.Y + 5.f, nullptr, 2.f);
	}
}

void AIkkiHUD::DrawWarpMessage()
{
	const UIkkiWarpComponent* Warp = PlayerOwner->FindComponentByClass<UIkkiWarpComponent>();
	const FString Message = Warp ? Warp->GetRecentMessage() : FString();
	if (!Message.IsEmpty())
	{
		float Width = 0.f, Height = 0.f;
		GetTextSize(Message, Width, Height, nullptr, 1.8f);
		DrawText(Message, IkkiHudColors::Yellow, (Canvas->ClipX - Width) * 0.5f, Canvas->ClipY * 0.14f, nullptr, 1.8f);
	}
}

void AIkkiHUD::DrawBoostGauge(const APawn& ViewedPawn, float Top)
{
	const UIkkiBoostComponent* Boost = ViewedPawn.FindComponentByClass<UIkkiBoostComponent>();
	if (!Boost)
	{
		return;
	}

	const float Left = 40.f;
	const float Width = 240.f;
	const float Height = 14.f;
	DrawText(TEXT("Boost (Espace)"), FLinearColor::White, Left, Top, nullptr, 1.2f);
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), Left, Top + 28.f, Width, Height);
	const FLinearColor GaugeColor = Boost->IsExhausted() ? IkkiHudColors::Red : (Boost->IsBoosting() ? IkkiHudColors::Blue : FLinearColor::White);
	DrawRect(GaugeColor, Left, Top + 28.f, Width * Boost->GetReserveRatio(), Height);
}

namespace
{
	FString FormatLapTime(float Seconds)
	{
		const int32 Minutes = FMath::FloorToInt(Seconds / 60.f);
		return FString::Printf(TEXT("%d:%04.1f"), Minutes, Seconds - Minutes * 60.f);
	}
}

AIkkiRaceCourse* AIkkiHUD::FindRaceCourse() const
{
	TActorIterator<AIkkiRaceCourse> It(GetWorld());
	return It ? *It : nullptr;
}

void AIkkiHUD::DrawRaceMarker()
{
	const AIkkiRaceCourse* Course = FindRaceCourse();
	if (!Course)
	{
		return;
	}

	// Prochain anneau : une flèche verte au bord du grand cercle s'il n'est pas dedans.
	FVector2D OnScreen;
	const FVector GateLocation = Course->GetNextGateLocation();
	if (!ProjectIfInFront(GateLocation, OnScreen) || FVector2D::Distance(OnScreen, ScreenCenter) > SteerRadius)
	{
		DrawEdgeArrow(GateLocation, 18.f, IkkiHudColors::Green);
	}

	FString Text;
	if (!Course->IsRunning())
	{
		Text = TEXT("Course : passez l'anneau vert pour partir");
	}
	else
	{
		const int32 Next = Course->GetNextGateIndex();
		const FString GateText = Next == 0
			? FString(TEXT("arrivee"))
			: FString::Printf(TEXT("anneau %d/%d"), Next, Course->GetGateCount() - 1);
		Text = FString::Printf(TEXT("Course : %s - %s"), *GateText, *FormatLapTime(Course->GetCurrentLapTime()));
	}
	if (Course->GetLastLapTime() > 0.f)
	{
		Text += FString::Printf(TEXT("   Dernier tour %s   Meilleur %s"),
			*FormatLapTime(Course->GetLastLapTime()), *FormatLapTime(Course->GetBestLapTime()));
	}

	float Width = 0.f, Height = 0.f;
	GetTextSize(Text, Width, Height, nullptr, 1.4f);
	DrawText(Text, IkkiHudColors::Green, (Canvas->ClipX - Width) * 0.5f, 30.f, nullptr, 1.4f);
}
