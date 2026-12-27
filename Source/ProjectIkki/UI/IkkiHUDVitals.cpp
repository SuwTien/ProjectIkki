#include "UI/IkkiHUD.h"

#include "Combat/IkkiHealthComponent.h"
#include "Core/IkkiLevelText.h"
#include "Data/IkkiItemDefinition.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Flight/IkkiBoostComponent.h"
#include "GameFramework/Pawn.h"
#include "Inventory/IkkiLoadoutComponent.h"
#include "Skills/IkkiFluxComponent.h"
#include "UI/Hud/IkkiHudPaint.h"
#include "UI/IkkiHUDColors.h"
#include "UI/Kit/IkkiIconLibrary.h"
#include "UI/Kit/IkkiUiStyle.h"

// Cadran en haut à gauche (idée de Ced) : vie en rouge à gauche, bouclier à droite, de bas en haut ;
// Flux dessous. Boost au milieu en bas, pour le voir pendant qu'on s'en sert. Et les coups reçus.

namespace
{
	/** Côté des images du cadran (Data/Interface/cadran*.png) à l'écran. */
	constexpr float DialSize = 256.f;
	/** Part de l'image où se trouvent le haut et le bas de l'anneau. */
	constexpr float DialRingTop = 0.06f;
	constexpr float DialRingBottom = 0.94f;
	const FVector2D DialCorner(24.f, 20.f);
	/** Sous cette part de vie, la vie clignote. */
	constexpr float DialLowHealth = 0.3f;

	/** Une moitié de l'anneau, remplie de bas en haut. L'image est la moitié gauche ; la droite est son reflet. */
	void DrawDialHalf(const FIkkiHudPaint& Paint, bool bRight, float Ratio, const FLinearColor& Color)
	{
		const float Top = FMath::Lerp(DialRingBottom, DialRingTop, FMath::Clamp(Ratio, 0.f, 1.f));
		if (Ratio > 0.f)
		{
			Paint.Image(IkkiIconLibrary::LoadDataTexture(TEXT("Interface/cadran_moitie.png")),
				DialCorner + FVector2D(0.f, Top * DialSize), FVector2D(DialSize, (1.f - Top) * DialSize), Color,
				FVector2D(bRight ? 1.f : 0.f, Top), FVector2D(bRight ? 0.f : 1.f, 1.f));
		}
	}
}

void AIkkiHUD::DrawVitals(const APawn& ViewedPawn)
{
	const FIkkiHudPaint Paint(*Canvas);
	const FVector2D Center = DialCorner + FVector2D(DialSize, DialSize) * 0.5f;
	const FSlateFontInfo SmallFont = IkkiUiStyle::SmallFont();

	Paint.Image(IkkiIconLibrary::LoadDataTexture(TEXT("Interface/cadran.png")), DialCorner, FVector2D(DialSize, DialSize), IkkiUiStyle::Panel().CopyWithNewOpacity(0.7f));
	if (const UIkkiHealthComponent* Health = ViewedPawn.FindComponentByClass<UIkkiHealthComponent>())
	{
		HitFeedback.Update(ViewedPawn, *Health, GetWorld()->GetDeltaSeconds());
		const float Ratio = Health->GetHealthRatio();
		const float Blink = Ratio < DialLowHealth ? 0.6f + 0.4f * FMath::Sin(GetWorld()->GetTimeSeconds() * 9.f) : 1.f;

		// Vie : fond éteint, part qu'on vient de perdre en blanc, puis la vie.
		DrawDialHalf(Paint, false, 1.f, IkkiHudColors::Red.CopyWithNewOpacity(0.15f));
		DrawDialHalf(Paint, false, HitFeedback.GetTrailingRatio(), FLinearColor(1.f, 1.f, 1.f, 0.85f));
		DrawDialHalf(Paint, false, Ratio, FLinearColor(Blink, 0.06f, 0.04f));
		// Bouclier : celui de l'avion, plein = moitié droite pleine ; la compétence s'y ajoute.
		DrawDialHalf(Paint, true, 1.f, IkkiHudColors::Blue.CopyWithNewOpacity(0.15f));
		DrawDialHalf(Paint, true, Health->GetShieldRatio(), IkkiHudColors::Blue);

		Paint.Text(TEXT("VIE"), Center - FVector2D(0.f, 66.f), SmallFont, IkkiHudColors::Red, 0.5f);
		Paint.Text(FString::FromInt(FMath::CeilToInt(Health->GetHealth())), Center - FVector2D(0.f, 54.f),
			FIkkiHudPaint::Resize(IkkiUiStyle::TitleFont(), 30.f), Ratio < DialLowHealth ? IkkiHudColors::Red : IkkiUiStyle::Text(), 0.5f);
		Paint.Text(FString::Printf(TEXT("sur %d"), FMath::RoundToInt(Health->MaxHealth)), Center - FVector2D(0.f, 6.f), SmallFont, IkkiUiStyle::TextDim(), 0.5f);
		Paint.Text(TEXT("BOUCLIER"), Center + FVector2D(0.f, 22.f), SmallFont, IkkiHudColors::Blue, 0.5f);
		Paint.Text(FString::FromInt(FMath::CeilToInt(Health->GetShield())), Center + FVector2D(0.f, 37.f), IkkiUiStyle::ButtonFont(), IkkiUiStyle::Text(), 0.5f);
	}
	Paint.Image(IkkiIconLibrary::LoadDataTexture(TEXT("Interface/cadran_trait.png")), DialCorner, FVector2D(DialSize, DialSize), IkkiUiStyle::Line());

	// Flux des compétences, couché dessous.
	const float FluxTop = DialCorner.Y + DialSize + 8.f;
	const float FluxWidth = DialSize - 16.f;
	if (const UIkkiFluxComponent* Flux = ViewedPawn.FindComponentByClass<UIkkiFluxComponent>())
	{
		Paint.Gauge(FVector2D(FIkkiHudPaint::ScreenMargin, FluxTop), FVector2D(FluxWidth, 16.f), Flux->GetFlux() / FMath::Max(1.f, Flux->GetMaxFlux()), IkkiHudColors::Violet);
		Paint.Text(FString::Printf(TEXT("FLUX %d"), FMath::FloorToInt(Flux->GetFlux())), FVector2D(FIkkiHudPaint::ScreenMargin, FluxTop + 18.f), SmallFont, IkkiUiStyle::Text());
	}

	// Classe de l'avion (choisie au hangar) : seuls les objets de cette classe ont un effet.
	const UIkkiLoadoutComponent* Loadout = ViewedPawn.FindComponentByClass<UIkkiLoadoutComponent>();
	if (Loadout && !Loadout->GetAircraftClasses().IsEmpty())
	{
		Paint.Text(FString::Printf(TEXT("%s  %s"), *IkkiAircraftClass::GetShipName(Loadout->GetAircraftClasses()), *IkkiLevelText::Make(Loadout->GetPilotLevel())),
			FVector2D(FIkkiHudPaint::ScreenMargin + FluxWidth, FluxTop + 18.f), SmallFont, IkkiUiStyle::Text(), 1.f);
	}
}

void AIkkiHUD::DrawBoost(const APawn& ViewedPawn)
{
	const UIkkiBoostComponent* Boost = ViewedPawn.FindComponentByClass<UIkkiBoostComponent>();
	if (!Boost)
	{
		return;
	}
	const FIkkiHudPaint Paint(*Canvas);
	const FVector2D Size(543.f, 16.f); // Largeur de la barre de compétences, juste dessous.
	const FVector2D Corner((Paint.GetScreenWidth() - Size.X) * 0.5f, 972.f);
	const FLinearColor Color = Boost->IsExhausted() ? IkkiHudColors::Red : (Boost->IsBoosting() ? IkkiHudColors::Yellow : IkkiHudColors::Orange);
	Paint.Gauge(Corner, Size, Boost->GetReserveRatio(), Color);
	Paint.Text(TEXT("BOOST"), Corner - FVector2D(0.f, 20.f), IkkiUiStyle::SmallFont(), IkkiUiStyle::Text());
	Paint.Text(Boost->IsExhausted() ? FString(TEXT("vide")) : FString::Printf(TEXT("%d %%"), FMath::RoundToInt(Boost->GetReserveRatio() * 100.f)),
		Corner + FVector2D(Size.X, -20.f), IkkiUiStyle::SmallFont(), IkkiUiStyle::Text(), 1.f);
}

void AIkkiHUD::DrawHitFeedback()
{
	const float Strength = HitFeedback.GetStrength();
	if (Strength <= 0.f)
	{
		return;
	}
	// Bords de l'écran : rouges si la vie est touchée, bleus si le bouclier a tout pris.
	const FIkkiHudPaint Paint(*Canvas);
	const bool bHealthHit = HitFeedback.GetHealthPoints() > 0.f;
	const FLinearColor EdgeColor = bHealthHit ? IkkiHudColors::Red : IkkiHudColors::Blue;
	Paint.Image(IkkiIconLibrary::LoadDataTexture(TEXT("Interface/choc.png")), FVector2D::ZeroVector,
		FVector2D(Paint.GetScreenWidth(), FIkkiHudPaint::ScreenHeight), EdgeColor.CopyWithNewOpacity(0.5f * Strength * Strength));

	// Points perdus à côté du cadran : la vie en rouge, le bouclier en bleu dessous.
	const FSlateFontInfo Font = FIkkiHudPaint::Resize(IkkiUiStyle::TitleFont(), 36.f);
	const float Opacity = FMath::Min(1.f, Strength * 2.f);
	const FVector2D Position = DialCorner + FVector2D(DialSize + 20.f, 16.f);
	if (bHealthHit)
	{
		Paint.Text(FString::Printf(TEXT("-%d vie"), FMath::CeilToInt(HitFeedback.GetHealthPoints())), Position, Font, IkkiHudColors::Red.CopyWithNewOpacity(Opacity));
	}
	if (HitFeedback.GetShieldPoints() > 0.f)
	{
		Paint.Text(FString::Printf(TEXT("-%d bouclier"), FMath::CeilToInt(HitFeedback.GetShieldPoints())), Position + FVector2D(0.f, 54.f), Font, IkkiHudColors::Blue.CopyWithNewOpacity(Opacity));
	}
}
