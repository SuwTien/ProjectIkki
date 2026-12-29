#include "UI/IkkiHUD.h"

#include "UI/IkkiHUDColors.h"
#include "Camera/PlayerCameraManager.h"
#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiCannonComponent.h"
#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiMissile.h"
#include "Combat/IkkiMissileLauncherComponent.h"
#include "EngineUtils.h"
#include "Combat/IkkiTargetableComponent.h"
#include "Combat/IkkiTurretComponent.h"
#include "Engine/Canvas.h"
#include "Flight/IkkiBoostComponent.h"
#include "Flight/IkkiFlightComponent.h"
#include "Flight/IkkiGroundSkimComponent.h"
#include "Flight/IkkiHorizonComponent.h"
#include "Flight/IkkiLandingComponent.h"
#include "Flight/IkkiRollComponent.h"
#include "Core/IkkiPlayerState.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Skills/IkkiSkillTargetingComponent.h"
#include "Town/IkkiTownCharacter.h"
#include "UI/Kit/IkkiUiStyle.h"

void AIkkiHUD::DrawHUD()
{
	Super::DrawHUD();
	ClickablePlayers.Reset();

	const APawn* ViewedPawn = PlayerOwner ? PlayerOwner->GetPawn() : nullptr;
	if (!ViewedPawn || !Canvas || !PlayerOwner->PlayerCameraManager)
	{
		return;
	}

	ScreenCenter = FVector2D(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.5f);
	DrawNameTags(*ViewedPawn); // En premier : le reste du HUD passe par-dessus.
	DrawWarpMessage();
	DrawFormation();
	if (ViewedPawn->IsA<AIkkiTownCharacter>())
	{
		DrawTown(*ViewedPawn);
		return;
	}

	const UIkkiFlightComponent* Flight = ViewedPawn->FindComponentByClass<UIkkiFlightComponent>();
	if (!Flight)
	{
		return;
	}
	SteerRadius = 0.5f * SteerCircleHeightFraction * Canvas->ClipY;

	DrawCircle(ScreenCenter, SteerRadius, IkkiUiStyle::Line().CopyWithNewOpacity(0.35f));
	DrawTracers(*ViewedPawn);
	DrawMissileTrails();
	DrawAimCircle(*ViewedPawn);
	DrawTurretCannon(*ViewedPawn);
	DrawTargetMarkers(*ViewedPawn);
	DrawRaceMarker();
	DrawHitFeedback(); // Sous les panneaux, qui restent lisibles.
	DrawFlightPanels(*ViewedPawn, *Flight);
	DrawSkillBar(*ViewedPawn);
	DrawFlightMessages(*ViewedPawn);
	if (const UIkkiSkillTargetingComponent* Targeting = GetActiveTargeting())
	{
		DrawSkillTargets(*Targeting);
	}
	DrawPointer(*Flight); // En dernier : il passe par-dessus la liste de la formation.
}

void AIkkiHUD::DrawPointer(const UIkkiFlightComponent& Flight)
{
	const UIkkiSkillTargetingComponent* Targeting = GetActiveTargeting();
	if (!Targeting && (UIkkiTurretComponent::IsTurretOn(Flight.GetOwner()) || UIkkiLandingComponent::IsLanding(Flight.GetOwner())))
	{
		return; // La souris tourne la vue : pas de curseur.
	}
	const FVector2D Pointer = SteerToScreen(Targeting ? Targeting->GetPointer() : Flight.GetSteerCursor());
	const FLinearColor Color = Targeting ? IkkiHudColors::Green : FLinearColor::White;
	DrawCircle(Pointer, PointerRadius, Color, 16);
	DrawCross(Pointer, PointerRadius * 1.6f, Color);
}

void AIkkiHUD::DrawAimCircle(const APawn& ViewedPawn)
{
	const UIkkiAimComponent* Aim = ViewedPawn.FindComponentByClass<UIkkiAimComponent>();
	if (!Aim)
	{
		return;
	}

	// Cible verrouillée dans le cercle : rouge à portée du canon, orange à portée des missiles, jaune plus loin (le canon tire, mais manque souvent). Sinon blanc.
	const UIkkiCannonComponent* Cannon = ViewedPawn.FindComponentByClass<UIkkiCannonComponent>();
	const UIkkiMissileLauncherComponent* Missiles = ViewedPawn.FindComponentByClass<UIkkiMissileLauncherComponent>();
	const bool bOnTarget = Cannon && Cannon->IsLockedTargetInCannonRange();
	const bool bFarShot = !bOnTarget && Cannon && Cannon->CanHitLockedTarget();
	const bool bMissileRange = !bOnTarget && Missiles && Missiles->CanGuideToLockedTarget();
	const float Radius = AngleToScreenRadius(Aim->Settings.AimHalfAngle);
	const FLinearColor Color = bOnTarget ? IkkiHudColors::Red : (bMissileRange ? IkkiHudColors::Orange : (bFarShot ? IkkiHudColors::Yellow : FLinearColor(1.f, 1.f, 1.f, 0.8f)));
	DrawCircle(ScreenCenter, Radius, Color, 32);
	DrawCross(ScreenCenter, 4.f, bOnTarget ? IkkiHudColors::Red : IkkiHudColors::Light);
}

void AIkkiHUD::DrawTurretCannon(const APawn& ViewedPawn)
{
	const UIkkiTurretComponent* Turret = ViewedPawn.FindComponentByClass<UIkkiTurretComponent>();
	if (!Turret || !Turret->IsDeployed() || Turret->IsCannonOnView())
	{
		return;
	}
	// Direction seule, depuis la caméra : la croix rejoint le centre de l'écran quand le canon est aligné.
	const FVector Far = PlayerOwner->PlayerCameraManager->GetCameraLocation() + Turret->GetCannonRotation().Vector() * 100000.f;
	FVector2D OnScreen;
	if (ProjectIfInFront(Far, OnScreen))
	{
		DrawCross(OnScreen, 14.f, IkkiHudColors::Orange);
	}
}

void AIkkiHUD::DrawTargetMarkers(const APawn& ViewedPawn)
{
	TArray<UIkkiTargetableComponent*> Targets;
	UIkkiTargetableComponent::GetAllTargets(GetWorld(), Targets);

	const UIkkiAimComponent* Aim = ViewedPawn.FindComponentByClass<UIkkiAimComponent>();
	const UIkkiTargetableComponent* Locked = Aim ? Aim->GetLockedTarget() : nullptr;

	for (const UIkkiTargetableComponent* Target : Targets)
	{
		if (Target->GetOwner() == &ViewedPawn)
		{
			continue;
		}

		const bool bLocked = Target == Locked;
		const bool bImportant = Target->IsTargetingPlayer() || bLocked;
		const float DistSq = FVector::DistSquared(Target->GetTargetLocation(), ViewedPawn.GetActorLocation());
		if (!bImportant && DistSq > FMath::Square(MarkerRange))
		{
			// Loin : un petit point de sa couleur, pour voir où sont les mobs (Ced). Il rapetisse et s'efface
			// en douceur avec la distance, jusqu'à disparaître à DotRange.
			FVector2D FarOnScreen;
			if (Target->IsAlwaysVisible())
			{
				// Avion d'un joueur : point plein et un peu plus gros, à toute distance (test à deux du 22/12).
				if (ProjectIfInFront(Target->GetTargetLocation(), FarOnScreen))
				{
					const float Size = FarDotSize + 2.f;
					DrawRect(Target->GetMarkerColor(), FarOnScreen.X - Size * 0.5f, FarOnScreen.Y - Size * 0.5f, Size, Size);
				}
			}
			else if (DistSq <= FMath::Square(DotRange) && ProjectIfInFront(Target->GetTargetLocation(), FarOnScreen))
			{
				// Reste bien visible longtemps, puis s'efface vite sur la fin (courbe au cube).
				const float Fade = 1.f - FMath::Pow(FMath::GetRangePct(MarkerRange, DotRange, FMath::Sqrt(DistSq)), 3.f);
				// Reste tout petit (1 px au plus loin) presque tout le temps ; ne grossit qu'en arrivant près de MarkerRange (Ced).
				const float Size = FMath::Lerp(1.f, FarDotSize, FMath::Pow(Fade, 6.f));
				FLinearColor DotColor = Target->GetMarkerColor();
				DotColor.A = Fade;
				DrawRect(DotColor, FarOnScreen.X - Size * 0.5f, FarOnScreen.Y - Size * 0.5f, Size, Size);
			}
			continue;
		}

		FVector2D OnScreen;
		if (ProjectIfInFront(Target->GetTargetLocation(), OnScreen))
		{
			// Le petit point reste aussi sous le carré tant que le mob est trop loin pour être vu (Ced).
			if (DistSq > FMath::Square(NearDotRange))
			{
				DrawRect(Target->GetMarkerColor(), OnScreen.X - FarDotSize * 0.5f, OnScreen.Y - FarDotSize * 0.5f, FarDotSize, FarDotSize);
			}

			// La cible ciblée : un gros triangle partout où elle est visible à l'écran.
			if (bLocked && OnScreen.X >= 0.f && OnScreen.X <= Canvas->ClipX && OnScreen.Y >= 0.f && OnScreen.Y <= Canvas->ClipY)
			{
				DrawLockedMarker(OnScreen, *Target->GetOwner());
				continue;
			}

			// Devant la caméra et dans le grand cercle : un carré sur la cible, rouge si on peut la verrouiller (Maj), jaune si trop loin.
			if (FVector2D::Distance(OnScreen, ScreenCenter) <= SteerRadius)
			{
				DrawSquare(OnScreen, 18.f, Aim && Aim->IsInLockRange(*Target) ? IkkiHudColors::Red : IkkiHudColors::Yellow);
				continue;
			}
		}

		// Sinon : une flèche au bord du grand cercle, dans la direction de la cible.
		DrawEdgeArrow(Target->GetTargetLocation(), bImportant ? 26.f : 12.f, bImportant ? IkkiHudColors::Red : IkkiHudColors::Yellow);
	}
}

void AIkkiHUD::DrawLockedMarker(const FVector2D& OnScreen, const AActor& TargetActor)
{
	// Gros triangle pointe en bas autour de la cible, et sa vie au-dessus.
	const float Size = 46.f;
	const FVector2D Bottom = OnScreen + FVector2D(0.f, Size);
	const FVector2D TopLeft = OnScreen + FVector2D(-Size, -Size * 0.8f);
	const FVector2D TopRight = OnScreen + FVector2D(Size, -Size * 0.8f);
	DrawLine(TopLeft.X, TopLeft.Y, TopRight.X, TopRight.Y, IkkiHudColors::Red, 3.f);
	DrawLine(TopRight.X, TopRight.Y, Bottom.X, Bottom.Y, IkkiHudColors::Red, 3.f);
	DrawLine(Bottom.X, Bottom.Y, TopLeft.X, TopLeft.Y, IkkiHudColors::Red, 3.f);

	if (const UIkkiHealthComponent* Health = TargetActor.FindComponentByClass<UIkkiHealthComponent>())
	{
		const float Width = Size * 2.f;
		const float Top = TopLeft.Y - 14.f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), TopLeft.X, Top, Width, 6.f);
		DrawRect(IkkiHudColors::Red, TopLeft.X, Top, Width * Health->GetHealthRatio(), 6.f);
	}
}
