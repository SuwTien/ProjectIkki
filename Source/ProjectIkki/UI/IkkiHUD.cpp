#include "UI/IkkiHUD.h"

#include "Camera/PlayerCameraManager.h"
#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiCannonComponent.h"
#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiMissile.h"
#include "Combat/IkkiMissileLauncherComponent.h"
#include "EngineUtils.h"
#include "Combat/IkkiTargetableComponent.h"
#include "Engine/Canvas.h"
#include "Flight/IkkiBoostComponent.h"
#include "Flight/IkkiFlightComponent.h"
#include "Flight/IkkiGroundSkimComponent.h"
#include "Flight/IkkiHorizonComponent.h"
#include "Flight/IkkiRollComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace
{
	const FLinearColor HudLight(1.f, 1.f, 1.f, 0.35f);
	const FLinearColor HudYellow(1.f, 0.85f, 0.2f);
	const FLinearColor HudRed(1.f, 0.15f, 0.1f);
	const FLinearColor HudBlue(0.3f, 0.8f, 1.f);
}

void AIkkiHUD::DrawHUD()
{
	Super::DrawHUD();

	const APawn* ViewedPawn = PlayerOwner ? PlayerOwner->GetPawn() : nullptr;
	const UIkkiFlightComponent* Flight = ViewedPawn ? ViewedPawn->FindComponentByClass<UIkkiFlightComponent>() : nullptr;
	if (!Flight || !Canvas || !PlayerOwner->PlayerCameraManager)
	{
		return;
	}

	ScreenCenter = FVector2D(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.5f);
	SteerRadius = 0.5f * SteerCircleHeightFraction * Canvas->ClipY;

	DrawSteerCircle(*Flight);
	DrawTracers(*ViewedPawn);
	DrawMissileTrails();
	DrawAimCircle(*ViewedPawn);
	DrawTargetMarkers(*ViewedPawn);
	DrawStatusTexts(*ViewedPawn, *Flight);
}

void AIkkiHUD::DrawSteerCircle(const UIkkiFlightComponent& Flight)
{
	DrawCircle(ScreenCenter, SteerRadius, HudLight);

	// Y du curseur positif vers le haut, Y de l'écran positif vers le bas.
	const FVector2D Cursor = Flight.GetSteerCursor();
	DrawCross(ScreenCenter + FVector2D(Cursor.X, -Cursor.Y) * SteerRadius, 10.f, HudYellow);
}

void AIkkiHUD::DrawAimCircle(const APawn& ViewedPawn)
{
	const UIkkiAimComponent* Aim = ViewedPawn.FindComponentByClass<UIkkiAimComponent>();
	if (!Aim)
	{
		return;
	}

	// Rouge : la cible ciblée est dans le cercle (le canon touche). Orange : une cible est dans le cercle, Maj pour la cibler.
	const bool bOnTarget = Aim->IsLockedTargetInAim();
	const bool bCanLock = !bOnTarget && Aim->FindAimedTarget() != nullptr;
	const float Radius = AngleToScreenRadius(Aim->Settings.AimHalfAngle);
	const FLinearColor Color = bOnTarget ? HudRed : (bCanLock ? FLinearColor(1.f, 0.55f, 0.1f) : FLinearColor(1.f, 1.f, 1.f, 0.8f));
	DrawCircle(ScreenCenter, Radius, Color, 32);
	DrawCross(ScreenCenter, 4.f, bOnTarget ? HudRed : HudLight);
}

void AIkkiHUD::DrawTargetMarkers(const APawn& ViewedPawn)
{
	TArray<UIkkiTargetableComponent*> Targets;
	UIkkiTargetableComponent::GetAllTargets(GetWorld(), Targets);

	const UIkkiAimComponent* Aim = ViewedPawn.FindComponentByClass<UIkkiAimComponent>();
	const UIkkiTargetableComponent* Locked = Aim ? Aim->GetLockedTarget() : nullptr;

	const APlayerCameraManager* CameraManager = PlayerOwner->PlayerCameraManager;
	const FVector CameraLocation = CameraManager->GetCameraLocation();
	const FRotator CameraRotation = CameraManager->GetCameraRotation();

	for (const UIkkiTargetableComponent* Target : Targets)
	{
		if (Target->GetOwner() == &ViewedPawn)
		{
			continue;
		}

		const bool bLocked = Target == Locked;
		const FVector Local = CameraRotation.UnrotateVector(Target->GetTargetLocation() - CameraLocation);
		if (Local.X > 0.f)
		{
			const FVector Projected = Project(Target->GetTargetLocation());
			const FVector2D OnScreen(Projected.X, Projected.Y);

			// La cible ciblée : un gros triangle partout où elle est visible à l'écran.
			if (bLocked && OnScreen.X >= 0.f && OnScreen.X <= Canvas->ClipX && OnScreen.Y >= 0.f && OnScreen.Y <= Canvas->ClipY)
			{
				DrawLockedMarker(OnScreen, *Target->GetOwner());
				continue;
			}

			// Devant la caméra et dans le grand cercle : un carré sur la cible.
			if (FVector2D::Distance(OnScreen, ScreenCenter) <= SteerRadius)
			{
				DrawSquare(OnScreen, 18.f, HudYellow);
				continue;
			}
		}

		// Sinon : une flèche au bord du grand cercle, dans la direction de la cible.
		const FVector2D Direction = FVector2D(Local.Y, -Local.Z).GetSafeNormal();
		if (!Direction.IsNearlyZero())
		{
			const float Size = (Target->IsTargetingPlayer() || bLocked) ? 26.f : 12.f;
			const FLinearColor Color = (Target->IsTargetingPlayer() || bLocked) ? HudRed : HudYellow;
			DrawArrow(ScreenCenter + Direction * (SteerRadius + 8.f + Size), Direction, Size, Color);
		}
	}
}

void AIkkiHUD::DrawLockedMarker(const FVector2D& OnScreen, const AActor& TargetActor)
{
	// Gros triangle pointe en bas autour de la cible, et sa vie au-dessus.
	const float Size = 46.f;
	const FVector2D Bottom = OnScreen + FVector2D(0.f, Size);
	const FVector2D TopLeft = OnScreen + FVector2D(-Size, -Size * 0.8f);
	const FVector2D TopRight = OnScreen + FVector2D(Size, -Size * 0.8f);
	DrawLine(TopLeft.X, TopLeft.Y, TopRight.X, TopRight.Y, HudRed, 3.f);
	DrawLine(TopRight.X, TopRight.Y, Bottom.X, Bottom.Y, HudRed, 3.f);
	DrawLine(Bottom.X, Bottom.Y, TopLeft.X, TopLeft.Y, HudRed, 3.f);

	if (const UIkkiHealthComponent* Health = TargetActor.FindComponentByClass<UIkkiHealthComponent>())
	{
		const float Width = Size * 2.f;
		const float Top = TopLeft.Y - 14.f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), TopLeft.X, Top, Width, 6.f);
		DrawRect(HudRed, TopLeft.X, Top, Width * Health->GetHealthRatio(), 6.f);
	}
}

void AIkkiHUD::DrawTracers(const APawn& ViewedPawn)
{
	const UIkkiCannonComponent* Cannon = ViewedPawn.FindComponentByClass<UIkkiCannonComponent>();
	if (!Cannon)
	{
		return;
	}

	for (const FIkkiTracer& Tracer : Cannon->GetTracers())
	{
		DrawWorldLine(Tracer.Start, Tracer.End, HudYellow, 2.f);
	}
}

void AIkkiHUD::DrawMissileTrails()
{
	for (TActorIterator<AIkkiMissile> It(GetWorld()); It; ++It)
	{
		const TArray<FVector>& Trail = It->GetTrail();
		for (int32 Index = 1; Index < Trail.Num(); ++Index)
		{
			DrawWorldLine(Trail[Index - 1], Trail[Index], FLinearColor(0.9f, 0.9f, 0.9f, 0.7f), 3.f);
		}
		if (Trail.Num() > 0)
		{
			DrawWorldLine(Trail.Last(), It->GetActorLocation(), FLinearColor(0.9f, 0.9f, 0.9f, 0.7f), 3.f);
		}
	}
}

void AIkkiHUD::DrawWorldLine(const FVector& Start, const FVector& End, const FLinearColor& Color, float Thickness)
{
	// On ne dessine que les segments entièrement devant la caméra.
	const APlayerCameraManager* CameraManager = PlayerOwner->PlayerCameraManager;
	const FVector CameraLocation = CameraManager->GetCameraLocation();
	const FVector CameraForward = CameraManager->GetCameraRotation().Vector();
	if (FVector::DotProduct(Start - CameraLocation, CameraForward) <= 0.f || FVector::DotProduct(End - CameraLocation, CameraForward) <= 0.f)
	{
		return;
	}
	const FVector A = Project(Start);
	const FVector B = Project(End);
	DrawLine(A.X, A.Y, B.X, B.Y, Color, Thickness);
}

void AIkkiHUD::DrawStatusTexts(const APawn& ViewedPawn, const UIkkiFlightComponent& Flight)
{
	static const TCHAR* ThrottleNames[] = { TEXT("lente"), TEXT("normale"), TEXT("rapide") };
	const FString SpeedText = FString::Printf(TEXT("Vitesse : %d km/h (%s)"),
		FMath::RoundToInt(Flight.GetSpeed() * 0.036f),
		ThrottleNames[static_cast<int32>(Flight.GetThrottle())]);
	DrawText(SpeedText, FLinearColor::White, 40.f, 40.f, nullptr, 1.5f);

	if (const UIkkiHorizonComponent* Horizon = ViewedPawn.FindComponentByClass<UIkkiHorizonComponent>())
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
			DrawText(SkimText, HudYellow, 40.f, 135.f, nullptr, 1.2f);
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
	DrawRect(Boost->IsBoosting() ? HudBlue : FLinearColor::White, Left, Top + 28.f, Width * Boost->GetReserveRatio(), Height);
}

float AIkkiHUD::AngleToScreenRadius(float HalfAngleDegrees) const
{
	const float HalfFov = FMath::DegreesToRadians(PlayerOwner->PlayerCameraManager->GetFOVAngle() * 0.5f);
	return Canvas->ClipX * 0.5f * FMath::Tan(FMath::DegreesToRadians(HalfAngleDegrees)) / FMath::Tan(HalfFov);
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

void AIkkiHUD::DrawSquare(const FVector2D& Center, float HalfSize, const FLinearColor& Color)
{
	const float L = Center.X - HalfSize, R = Center.X + HalfSize, T = Center.Y - HalfSize, B = Center.Y + HalfSize;
	DrawLine(L, T, R, T, Color, 2.f);
	DrawLine(R, T, R, B, Color, 2.f);
	DrawLine(R, B, L, B, Color, 2.f);
	DrawLine(L, B, L, T, Color, 2.f);
}

void AIkkiHUD::DrawArrow(const FVector2D& Tip, const FVector2D& Direction, float Size, const FLinearColor& Color)
{
	const FVector2D Side(-Direction.Y, Direction.X);
	const FVector2D Back = Tip - Direction * Size;
	const FVector2D A = Back + Side * Size * 0.6f;
	const FVector2D B = Back - Side * Size * 0.6f;
	DrawLine(Tip.X, Tip.Y, A.X, A.Y, Color, 2.5f);
	DrawLine(A.X, A.Y, B.X, B.Y, Color, 2.5f);
	DrawLine(B.X, B.Y, Tip.X, Tip.Y, Color, 2.5f);
}
