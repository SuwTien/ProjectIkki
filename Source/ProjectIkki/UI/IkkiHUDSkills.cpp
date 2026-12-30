#include "UI/IkkiHUD.h"

#include "Engine/Canvas.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/IkkiLoadoutComponent.h"
#include "Skills/IkkiSkillBar.h"
#include "Skills/IkkiSkillCatalog.h"
#include "Skills/IkkiFluxComponent.h"
#include "Skills/IkkiSkillComponent.h"
#include "UI/Hud/IkkiHudPaint.h"
#include "UI/Kit/IkkiIconLibrary.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "Engine/Texture2D.h"
#include "UI/Inventory/SIkkiItemSlot.h"
#include "UI/Skills/SIkkiSkillSlot.h"

// Barre de compétences du HUD (touches 1 à 0).

namespace
{
	constexpr float HudSkillSize = 48.f;
	constexpr float HudSkillGap = 7.f;
	const FVector2D HudSkillBox(HudSkillSize, HudSkillSize);

	/** Buffs reçus : des cases plus petites. */
	constexpr float HudOtherBuffSize = 36.f;

	/** Bord gauche de la barre, centrée en bas. */
	float GetSkillBarLeft(const FIkkiHudPaint& Paint)
	{
		return (Paint.GetScreenWidth() - UIkkiSkillBar::SlotCount * HudSkillSize - (UIkkiSkillBar::SlotCount - 1) * HudSkillGap) * 0.5f;
	}

	/** Texte centré dans une case. */
	void DrawInSkillBox(const FIkkiHudPaint& Paint, const FVector2D& Corner, const FString& Text, float Size, const FLinearColor& Color)
	{
		const FSlateFontInfo Font = FIkkiHudPaint::Resize(IkkiUiStyle::ButtonFont(), Size);
		Paint.Text(Text, Corner + FVector2D(HudSkillSize * 0.5f, (HudSkillSize - Paint.Measure(Text, Font).Y) * 0.5f), Font, Color, 0.5f);
	}
}

void AIkkiHUD::DrawSkillBar(const APawn& ViewedPawn)
{
	const UIkkiLoadoutComponent* Loadout = ViewedPawn.FindComponentByClass<UIkkiLoadoutComponent>();
	const UIkkiSkillComponent* Skills = ViewedPawn.FindComponentByClass<UIkkiSkillComponent>();
	UGameInstance* Instance = PlayerOwner ? PlayerOwner->GetGameInstance() : nullptr;
	UIkkiSkillBar* Bar = Instance ? Instance->GetSubsystem<UIkkiSkillBar>() : nullptr;
	const UIkkiSkillCatalog* Catalog = Instance ? Instance->GetSubsystem<UIkkiSkillCatalog>() : nullptr;
	if (!Loadout || !Skills || !Bar || !Catalog || Loadout->GetAircraftClasses().IsEmpty())
	{
		return;
	}

	const FIkkiHudPaint Paint(*Canvas);
	const float Left = GetSkillBarLeft(Paint);
	const float Top = FIkkiHudPaint::ScreenHeight - FIkkiHudPaint::ScreenMargin - HudSkillSize;
	const FSlateFontInfo TinyFont = FIkkiHudPaint::Resize(IkkiUiStyle::SmallFont(), 9.f);

	const UIkkiFluxComponent* FluxGauge = ViewedPawn.FindComponentByClass<UIkkiFluxComponent>();
	for (int32 Index = 0; Index < UIkkiSkillBar::SlotCount; ++Index)
	{
		const FVector2D Corner(Left + Index * (HudSkillSize + HudSkillGap), Top);
		const FName SlotId = Bar->GetSlot(Loadout->GetAircraftClasses(), Index);
		const int32 Rank = Loadout->GetSkillRank(SlotId);
		// Achetée : avec les maîtrises du pilote (son vrai coût en Flux). Sinon son premier rang, éteint.
		const FIkkiSkillDefinition* Skill = Rank > 0 ? Skills->FindOwnedSkill(SlotId) : Catalog->FindRank(SlotId, 1);
		if (!Skill)
		{
			Paint.Frame(Corner, HudSkillBox, IkkiUiStyle::Panel().CopyWithNewOpacity(0.4f), IkkiUiStyle::Line().CopyWithNewOpacity(0.25f));
		}
		else
		{
			float Duration = 0.f;
			const float CooldownLeft = Skills->GetCooldownLeft(Skill->Id, Duration);
			const float BuffLeft = Skills->GetBuffTimeLeft(Skill->Id);
			const bool bToggledOn = Skills->IsToggledOn(Skill->Id);
			const bool bEnoughFlux = bToggledOn || !FluxGauge || FluxGauge->GetFlux() >= Skill->FluxCost;
			const bool bReady = Rank > 0 && bEnoughFlux && (CooldownLeft <= 0.f || Duration < 1.f);

			// Prête : image et trait à pleine couleur. Pas achetée, en recharge ou pas assez de Flux : éteinte.
			// Buff en cours : trait blanc.
			const FLinearColor IconColor = Skill->Color.CopyWithNewOpacity(bReady ? 1.f : (Rank > 0 ? 0.45f : 0.2f));
			Paint.Frame(Corner, HudSkillBox, (Skill->Color * 0.18f).CopyWithNewOpacity(0.85f),
				BuffLeft > 0.f ? FLinearColor::White : IkkiUiStyle::Line().CopyWithNewOpacity(bReady ? 0.9f : 0.3f));
			// Touche et lettres dans les deux coins qui ne sont pas coupés.
			const FVector2D LabelPosition = Corner + FVector2D(HudSkillSize - 6.f, HudSkillSize - 17.f);
			const FString Letters = SIkkiItemSlot::MakeShortName(Skill->Name, Skill->Letters).ToString();
			if (UTexture2D* Image = IkkiIconLibrary::FindTexture(Skill->Icon))
			{
				Paint.Image(Image, Corner + FVector2D(7.f, 7.f), HudSkillBox - FVector2D(14.f, 14.f), IconColor);
				if (BuffLeft <= 0.f)
				{
					Paint.Text(Letters, LabelPosition, TinyFont, IkkiUiStyle::Text(), 1.f);
				}
			}
			else
			{
				DrawInSkillBox(Paint, Corner, Letters, 15.f, IconColor);
			}

			// Pas assez de Flux : voile violet.
			if (Rank > 0 && !bEnoughFlux)
			{
				Paint.Rect(Corner + FVector2D(4.f, 4.f), HudSkillBox - FVector2D(8.f, 8.f), FLinearColor(0.15f, 0.05f, 0.3f, 0.6f));
			}
			// Recharge : un voile sombre qui se retire, et les secondes restantes. Moins d'une seconde (soins) : rien, ça clignoterait.
			if (CooldownLeft > 0.f && Duration >= 1.f)
			{
				const float Covered = (HudSkillSize - 8.f) * FMath::Clamp(CooldownLeft / Duration, 0.f, 1.f);
				Paint.Rect(Corner + FVector2D(4.f, 4.f), FVector2D(HudSkillSize - 8.f, Covered), IkkiUiStyle::Background().CopyWithNewOpacity(0.75f));
				DrawInSkillBox(Paint, Corner, FString::FromInt(FMath::CeilToInt(CooldownLeft)), 17.f, FLinearColor::White);
			}
			// Temps restant du buff, ou compétence en marche, à la place des lettres.
			if (BuffLeft > 0.f)
			{
				Paint.Text(bToggledOn ? FString(TEXT("ON")) : FString::Printf(TEXT("%d s"), FMath::CeilToInt(BuffLeft)), LabelPosition, TinyFont, FLinearColor::White, 1.f);
			}
		}
		Paint.Text(SIkkiSkillSlot::GetKeyText(Index).ToString(), Corner + FVector2D(6.f, 2.f), TinyFont, IkkiUiStyle::Accent());
	}
}

void AIkkiHUD::DrawOtherBuffs(const APawn& ViewedPawn)
{
	const UIkkiLoadoutComponent* Loadout = ViewedPawn.FindComponentByClass<UIkkiLoadoutComponent>();
	const UIkkiSkillComponent* Skills = ViewedPawn.FindComponentByClass<UIkkiSkillComponent>();
	UGameInstance* Instance = PlayerOwner ? PlayerOwner->GetGameInstance() : nullptr;
	UIkkiSkillBar* Bar = Instance ? Instance->GetSubsystem<UIkkiSkillBar>() : nullptr;
	const UIkkiSkillCatalog* Catalog = Instance ? Instance->GetSubsystem<UIkkiSkillCatalog>() : nullptr;
	if (!Loadout || !Skills || !Bar || !Catalog || Loadout->GetAircraftClasses().IsEmpty())
	{
		return;
	}
	TArray<FName> BarIds;
	for (int32 Index = 0; Index < UIkkiSkillBar::SlotCount; ++Index)
	{
		BarIds.Add(Bar->GetSlot(Loadout->GetAircraftClasses(), Index));
	}

	const FIkkiHudPaint Paint(*Canvas);
	const FSlateFontInfo TinyFont = FIkkiHudPaint::Resize(IkkiUiStyle::SmallFont(), 9.f);
	const FVector2D Box(HudOtherBuffSize, HudOtherBuffSize);
	FVector2D Corner(GetSkillBarLeft(Paint) - HudSkillGap * 2.f - HudOtherBuffSize, FIkkiHudPaint::ScreenHeight - FIkkiHudPaint::ScreenMargin - HudOtherBuffSize);
	for (const FIkkiActiveBuff& Buff : Skills->GetRunningBuffs())
	{
		const FIkkiSkillDefinition* Skill = BarIds.Contains(Buff.SkillId) || BarIds.Contains(Buff.SourceId) ? nullptr : Catalog->FindRank(Buff.SkillId, 1);
		if (!Skill || Skill->IsToggle())
		{
			continue;
		}
		Paint.Frame(Corner, Box, (Skill->Color * 0.18f).CopyWithNewOpacity(0.85f), FLinearColor::White);
		if (UTexture2D* Image = IkkiIconLibrary::FindTexture(Skill->Icon))
		{
			Paint.Image(Image, Corner + FVector2D(6.f, 6.f), Box - FVector2D(12.f, 12.f), Skill->Color);
		}
		Paint.Text(FString::Printf(TEXT("%d s"), FMath::CeilToInt(Buff.EndTime - Skills->GetNetTime())), Corner + FVector2D(HudOtherBuffSize * 0.5f, -14.f), TinyFont, FLinearColor::White, 0.5f);
		Corner.X -= HudOtherBuffSize + HudSkillGap;
	}
}
