#include "UI/IkkiHUD.h"

#include "Engine/Canvas.h"
#include "Flight/IkkiBoostComponent.h"
#include "Flight/IkkiFlightComponent.h"
#include "Flight/IkkiGroundSkimComponent.h"
#include "Flight/IkkiHorizonComponent.h"
#include "Flight/IkkiRollComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

void AIkkiHUD::DrawHUD()
{
	Super::DrawHUD();

	const APawn* ViewedPawn = PlayerOwner ? PlayerOwner->GetPawn() : nullptr;
	const UIkkiFlightComponent* Flight = ViewedPawn ? ViewedPawn->FindComponentByClass<UIkkiFlightComponent>() : nullptr;
	if (!Flight || !Canvas)
	{
		return;
	}

	const FVector2D Center(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.5f);
	const float Radius = 0.18f * FMath::Min(Canvas->ClipX, Canvas->ClipY);
	const FLinearColor Light(1.f, 1.f, 1.f, 0.35f);

	DrawCircle(Center, Radius, Light);
	DrawCross(Center, 6.f, Light);

	// Y du curseur positif vers le haut, Y de l'écran positif vers le bas.
	const FVector2D Cursor = Flight->GetSteerCursor();
	DrawCross(Center + FVector2D(Cursor.X, -Cursor.Y) * Radius, 10.f, FLinearColor(1.f, 0.85f, 0.2f));

	static const TCHAR* ThrottleNames[] = { TEXT("lente"), TEXT("normale"), TEXT("rapide") };
	const FString Text = FString::Printf(TEXT("Vitesse : %d km/h (%s)"),
		FMath::RoundToInt(Flight->GetSpeed() * 0.036f),
		ThrottleNames[static_cast<int32>(Flight->GetThrottle())]);
	DrawText(Text, FLinearColor::White, 40.f, 40.f, nullptr, 1.5f);

	if (const UIkkiHorizonComponent* Horizon = ViewedPawn->FindComponentByClass<UIkkiHorizonComponent>())
	{
		const FString Mode = Horizon->IsAutoHorizon() ? TEXT("Horizon automatique (X)") : TEXT("Mode libre (X) - R maintenu : vue arriere et remise a plat");
		DrawText(Mode, FLinearColor::White, 40.f, 75.f, nullptr, 1.2f);
	}

	if (const UIkkiBoostComponent* Boost = ViewedPawn->FindComponentByClass<UIkkiBoostComponent>())
	{
		const FString BoostText = FString::Printf(TEXT("Boost (Espace) : %d %%"), FMath::RoundToInt(Boost->GetReserveRatio() * 100.f));
		DrawText(BoostText, Boost->IsBoosting() ? FLinearColor(0.3f, 0.8f, 1.f) : FLinearColor::White, 40.f, 105.f, nullptr, 1.2f);
	}

	if (const UIkkiRollComponent* Roll = ViewedPawn->FindComponentByClass<UIkkiRollComponent>())
	{
		const float Left = Roll->GetCooldownLeft();
		const FString RollText = Left > 0.f
			? FString::Printf(TEXT("Tonneau (double Q/D) : recharge %.1f s"), Left)
			: FString(TEXT("Tonneau (double Q/D) : pret"));
		DrawText(RollText, FLinearColor::White, 40.f, 135.f, nullptr, 1.2f);
	}

	if (const UIkkiGroundSkimComponent* Skim = ViewedPawn->FindComponentByClass<UIkkiGroundSkimComponent>())
	{
		const float Bonus = Skim->GetSpeedBonus();
		if (Bonus > 0.f)
		{
			const FString SkimText = FString::Printf(TEXT("Rase-mottes : +%d km/h"), FMath::RoundToInt(Bonus * 0.036f));
			DrawText(SkimText, FLinearColor(1.f, 0.85f, 0.2f), 40.f, 165.f, nullptr, 1.2f);
		}
	}
}

void AIkkiHUD::DrawCircle(const FVector2D& Center, float Radius, const FLinearColor& Color, int32 Segments)
{
	for (int32 Index = 0; Index < Segments; ++Index)
	{
		const float A0 = UE_TWO_PI * Index / Segments;
		const float A1 = UE_TWO_PI * (Index + 1) / Segments;
		const FVector2D P0 = Center + Radius * FVector2D(FMath::Cos(A0), FMath::Sin(A0));
		const FVector2D P1 = Center + Radius * FVector2D(FMath::Cos(A1), FMath::Sin(A1));
		DrawLine(P0.X, P0.Y, P1.X, P1.Y, Color, 1.5f);
	}
}

void AIkkiHUD::DrawCross(const FVector2D& Center, float Size, const FLinearColor& Color)
{
	DrawLine(Center.X - Size, Center.Y, Center.X + Size, Center.Y, Color, 2.f);
	DrawLine(Center.X, Center.Y - Size, Center.X, Center.Y + Size, Color, 2.f);
}
