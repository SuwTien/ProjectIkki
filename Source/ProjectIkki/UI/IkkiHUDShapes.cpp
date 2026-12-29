#include "UI/IkkiHUD.h"

#include "UI/IkkiHUDColors.h"
#include "Camera/PlayerCameraManager.h"
#include "Combat/IkkiCannonComponent.h"
#include "Combat/IkkiMissile.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

// Formes de base du HUD et dessins dans le monde (traînées), séparés pour garder des fichiers courts.

void AIkkiHUD::DrawTracers(const APawn& ViewedPawn)
{
	const UIkkiCannonComponent* Cannon = ViewedPawn.FindComponentByClass<UIkkiCannonComponent>();
	if (!Cannon)
	{
		return;
	}

	for (const FIkkiTracer& Tracer : Cannon->GetTracers())
	{
		DrawWorldLine(Tracer.Start, Tracer.End, IkkiHudColors::Yellow, 2.f);
	}
}

void AIkkiHUD::DrawMissileTrails()
{
	for (TActorIterator<AIkkiMissile> It(GetWorld()); It; ++It)
	{
		const TArray<FVector>& Trail = It->GetTrail();
		const FLinearColor Color = It->IsExplosive() ? FLinearColor(1.f, 0.55f, 0.1f, 0.9f) : FLinearColor(0.9f, 0.9f, 0.9f, 0.7f);
		const float Thickness = It->IsExplosive() ? 5.f : 3.f;
		for (int32 Index = 1; Index < Trail.Num(); ++Index)
		{
			DrawWorldLine(Trail[Index - 1], Trail[Index], Color, Thickness);
		}
		if (Trail.Num() > 0)
		{
			DrawWorldLine(Trail.Last(), It->GetActorLocation(), Color, Thickness);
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

bool AIkkiHUD::ProjectIfInFront(const FVector& WorldLocation, FVector2D& OutScreen)
{
	const APlayerCameraManager* CameraManager = PlayerOwner->PlayerCameraManager;
	if (FVector::DotProduct(WorldLocation - CameraManager->GetCameraLocation(), CameraManager->GetCameraRotation().Vector()) <= 0.f)
	{
		return false;
	}
	const FVector Projected = Project(WorldLocation);
	OutScreen = FVector2D(Projected.X, Projected.Y);
	return true;
}

void AIkkiHUD::DrawEdgeArrow(const FVector& WorldLocation, float Size, const FLinearColor& Color)
{
	// Direction de l'objet vue depuis la caméra, ramenée dans le plan de l'écran.
	const APlayerCameraManager* CameraManager = PlayerOwner->PlayerCameraManager;
	const FVector Local = CameraManager->GetCameraRotation().UnrotateVector(WorldLocation - CameraManager->GetCameraLocation());
	const FVector2D Direction = FVector2D(Local.Y, -Local.Z).GetSafeNormal();
	if (!Direction.IsNearlyZero())
	{
		DrawArrow(ScreenCenter + Direction * (SteerRadius + 8.f + Size), Direction, Size, Color);
	}
}
