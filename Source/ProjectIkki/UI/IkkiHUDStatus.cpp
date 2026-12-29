#include "UI/IkkiHUD.h"

#include "Combat/IkkiCannonComponent.h"
#include "Combat/IkkiMissileLauncherComponent.h"
#include "Engine/Canvas.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Flight/IkkiFlightComponent.h"
#include "Flight/IkkiGroundSkimComponent.h"
#include "Combat/IkkiTurretComponent.h"
#include "Flight/IkkiHorizonComponent.h"
#include "Flight/IkkiLandingComponent.h"
#include "Flight/IkkiRollComponent.h"
#include "Formation/IkkiFormationFlightComponent.h"
#include "GameFramework/Pawn.h"
#include "Inventory/IkkiInventory.h"
#include "UI/Hud/IkkiHudPaint.h"
#include "UI/IkkiHUDColors.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "World/IkkiTestArena.h"

// Panneaux du vol : le lieu en haut à droite, la vitesse et les armes en bas à droite. Le cadran : IkkiHUDVitals.cpp.

namespace
{
	const FVector2D FlightPanelSize(400.f, 208.f);
	constexpr float FlightPanelPadding = 20.f;

	/** Sous cette part, la réserve de munitions passe en orange. */
	constexpr float FlightLowAmmo = 0.2f;

	/** Munitions restantes d'une arme, en orange quand il en reste peu, en rouge quand c'est vide. */
	void DrawFlightAmmo(const FIkkiHudPaint& Paint, const FVector2D& Position, float Width, const TCHAR* Label, const FIkkiAmmo& Ammo)
	{
		const FLinearColor Color = Ammo.IsEmpty() ? IkkiHudColors::Red : (Ammo.GetRatio() < FlightLowAmmo ? IkkiHudColors::Orange : IkkiUiStyle::Line());
		Paint.Text(Label, Position, IkkiUiStyle::SmallFont(), IkkiUiStyle::TextDim());
		Paint.Text(Ammo.IsEmpty() ? FString(TEXT("VIDE")) : FString::FromInt(Ammo.GetCount()), Position + FVector2D(Width, 0.f), IkkiUiStyle::SmallFont(),
			Ammo.GetRatio() < FlightLowAmmo ? Color : IkkiUiStyle::Text(), 1.f);
		Paint.Gauge(Position + FVector2D(0.f, 21.f), FVector2D(Width, 8.f), Ammo.GetRatio(), Color);
	}

	/** Recharge d'une arme ou du tonneau : pleine et claire quand c'est prêt. */
	void DrawFlightCooldown(const FIkkiHudPaint& Paint, const FVector2D& Position, float Width, const TCHAR* Label, const TCHAR* Key, float Left, float Total)
	{
		const bool bReady = Left <= 0.f;
		Paint.Text(Label, Position, IkkiUiStyle::SmallFont(), bReady ? IkkiUiStyle::Accent() : IkkiUiStyle::TextDim());
		Paint.Text(bReady ? FString(Key) : FString::Printf(TEXT("%.1f s"), Left), Position + FVector2D(Width, 0.f),
			IkkiUiStyle::SmallFont(), IkkiUiStyle::TextDim(), 1.f);
		Paint.Gauge(Position + FVector2D(0.f, 21.f), FVector2D(Width, 8.f), bReady ? 1.f : 1.f - Left / FMath::Max(Total, 0.01f),
			bReady ? IkkiUiStyle::Line() : IkkiUiStyle::TextDim());
	}
}

void AIkkiHUD::DrawFlightPanels(const APawn& ViewedPawn, const UIkkiFlightComponent& Flight)
{
	// Zone actuelle (changée par les portails).
	const TActorIterator<AIkkiTestArena> Arena(GetWorld());
	DrawPlacePanel(Arena ? Arena->GetZoneName() : FString());
	DrawVitals(ViewedPawn);
	DrawBoost(ViewedPawn);
	DrawSpeedPanel(ViewedPawn, Flight);
	DrawFlightMode(ViewedPawn);
}

void AIkkiHUD::DrawPlacePanel(const FString& PlaceName)
{
	const FIkkiHudPaint Paint(*Canvas);
	const UIkkiInventory* Inventory = GetGameInstance()->GetSubsystem<UIkkiInventory>();
	const FString Credits = Inventory ? FString::Printf(TEXT("%d cr\u00E9dits"), Inventory->GetCredits()) : FString();
	const float TextWidth = FMath::Max(Paint.Measure(PlaceName, IkkiUiStyle::HeadingFont()).X, Paint.Measure(Credits, IkkiUiStyle::BodyFont()).X);

	const float Width = FMath::Max(220.f, TextWidth + FlightPanelPadding * 2.f);
	const FVector2D Corner(Paint.GetScreenWidth() - FIkkiHudPaint::ScreenMargin - Width, FIkkiHudPaint::ScreenMargin);
	Paint.Panel(Corner, FVector2D(Width, 82.f), IkkiUiStyle::Line());
	Paint.Text(PlaceName, Corner + FVector2D(FlightPanelPadding, 10.f), IkkiUiStyle::HeadingFont(), IkkiUiStyle::Text());
	Paint.Text(Credits, Corner + FVector2D(FlightPanelPadding, 46.f), IkkiUiStyle::BodyFont(), IkkiHudColors::Yellow);
}

void AIkkiHUD::DrawSpeedPanel(const APawn& ViewedPawn, const UIkkiFlightComponent& Flight)
{
	const FIkkiHudPaint Paint(*Canvas);
	const FVector2D Corner = FVector2D(Paint.GetScreenWidth(), FIkkiHudPaint::ScreenHeight) - FlightPanelSize - FVector2D(FIkkiHudPaint::ScreenMargin, FIkkiHudPaint::ScreenMargin);
	const float Left = Corner.X + FlightPanelPadding;
	const float Right = Corner.X + FlightPanelSize.X - FlightPanelPadding;
	Paint.Panel(Corner, FlightPanelSize, IkkiUiStyle::Line());

	// Vitesse en grand, et le bonus de rase-mottes à côté.
	const FString Speed = FString::FromInt(FMath::RoundToInt(FMath::Abs(Flight.GetSpeed()) * 0.036f));
	Paint.Text(Speed, FVector2D(Left, Corner.Y + 6.f), IkkiUiStyle::TitleFont(), IkkiUiStyle::Text());
	const float UnitLeft = Left + Paint.Measure(Speed, IkkiUiStyle::TitleFont()).X + 8.f;
	Paint.Text(TEXT("km/h"), FVector2D(UnitLeft, Corner.Y + 32.f), IkkiUiStyle::SmallFont(), IkkiUiStyle::TextDim());
	const UIkkiGroundSkimComponent* Skim = ViewedPawn.FindComponentByClass<UIkkiGroundSkimComponent>();
	const int32 SkimBonus = Skim && Flight.GetSpeed() >= 0.f && !UIkkiLandingComponent::IsLanding(&ViewedPawn) ? FMath::RoundToInt(Skim->GetSpeedBonus() * 0.036f) : 0;
	if (SkimBonus > 0)
	{
		Paint.Text(FString::Printf(TEXT("+%d rase-mottes"), SkimBonus), FVector2D(UnitLeft, Corner.Y + 13.f), IkkiUiStyle::SmallFont(), IkkiHudColors::Yellow);
	}
	Paint.Text(FString::Printf(TEXT("Alt. %d m"), FMath::RoundToInt32(FMath::Max(0.0, ViewedPawn.GetActorLocation().Z) * 0.01)),
		FVector2D(Right, Corner.Y + 32.f), IkkiUiStyle::SmallFont(), IkkiUiStyle::TextDim(), 1.f);

	// Gaz : un cran allumé par vitesse.
	static const TCHAR* ThrottleNames[] = { TEXT("lente"), TEXT("normale"), TEXT("rapide") };
	const int32 Throttle = static_cast<int32>(Flight.GetThrottle());
	constexpr float NotchWidth = 84.f;
	for (int32 Notch = 0; Notch < 3; ++Notch)
	{
		Paint.Rect(FVector2D(Left + Notch * (NotchWidth + 6.f), Corner.Y + 76.f), FVector2D(NotchWidth, 8.f),
			Notch <= Throttle ? IkkiUiStyle::Line() : IkkiUiStyle::Card().CopyWithNewOpacity(0.7f));
	}
	Paint.Text(Flight.GetSpeed() < 0.f ? TEXT("arri\u00E8re") : ThrottleNames[Throttle], FVector2D(Right, Corner.Y + 69.f), IkkiUiStyle::SmallFont(), IkkiUiStyle::Text(), 1.f);

	constexpr float CooldownWidth = 168.f;
	const float AmmoTop = Corner.Y + 150.f;
	if (const UIkkiCannonComponent* Cannon = ViewedPawn.FindComponentByClass<UIkkiCannonComponent>())
	{
		DrawFlightAmmo(Paint, FVector2D(Left, AmmoTop), CooldownWidth, TEXT("BALLES"), Cannon->Ammo);
	}
	if (const UIkkiMissileLauncherComponent* Launcher = ViewedPawn.FindComponentByClass<UIkkiMissileLauncherComponent>())
	{
		DrawFlightCooldown(Paint, FVector2D(Left, Corner.Y + 106.f), CooldownWidth, TEXT("MISSILE"), TEXT("clic droit"), Launcher->GetCooldownLeft(), Launcher->Settings.Cooldown);
		DrawFlightAmmo(Paint, FVector2D(Right - CooldownWidth, AmmoTop), CooldownWidth, TEXT("MISSILES"), Launcher->Ammo);
	}
	if (const UIkkiRollComponent* Roll = ViewedPawn.FindComponentByClass<UIkkiRollComponent>())
	{
		DrawFlightCooldown(Paint, FVector2D(Right - CooldownWidth, Corner.Y + 106.f), CooldownWidth, TEXT("TONNEAU"), TEXT("2x Q ou D"), Roll->GetCooldownLeft(), Roll->Settings.Cooldown);
	}
}

void AIkkiHUD::DrawFlightMode(const APawn& ViewedPawn)
{
	const FIkkiHudPaint Paint(*Canvas);
	const FVector2D Position(Paint.GetScreenWidth() - FIkkiHudPaint::ScreenMargin,
		FIkkiHudPaint::ScreenHeight - FIkkiHudPaint::ScreenMargin - FlightPanelSize.Y - 10.f - FIkkiHudPaint::ChipHeight);
	const UIkkiTurretComponent* Turret = ViewedPawn.FindComponentByClass<UIkkiTurretComponent>();
	if (Turret && Turret->IsDeployed())
	{
		Paint.Chip(Turret->IsTracking() ? TEXT("Mode tourelle   cible accroch\u00E9e") : TEXT("Mode tourelle"), Position, Turret->IsTracking() ? IkkiHudColors::Red : IkkiHudColors::Orange, 1.f);
		return;
	}
	const UIkkiFormationFlightComponent* FormationFlight = ViewedPawn.FindComponentByClass<UIkkiFormationFlightComponent>();
	if (FormationFlight && FormationFlight->IsFollowing())
	{
		Paint.Chip(TEXT("Accroch\u00E9 au chef   G : se d\u00E9crocher"), Position, IkkiHudColors::Green, 1.f);
	}
	else if (const UIkkiHorizonComponent* Horizon = ViewedPawn.FindComponentByClass<UIkkiHorizonComponent>())
	{
		Paint.Chip(Horizon->IsAutoHorizon() ? TEXT("X : horizon automatique") : TEXT("X : mode libre   R : vue arri\u00E8re, remise \u00E0 plat"), Position, IkkiUiStyle::TextDim(), 1.f);
	}
}
