#include "UI/IkkiHUD.h"

#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "UI/Hud/IkkiHudPaint.h"
#include "UI/IkkiHUDColors.h"
#include "World/IkkiRaceCourse.h"

// Course : chrono en haut de l'écran, flèche vers le prochain anneau.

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
			? FString(TEXT("arriv\u00E9e"))
			: FString::Printf(TEXT("anneau %d/%d"), Next, Course->GetGateCount() - 1);
		Text = FString::Printf(TEXT("Course : %s - %s"), *GateText, *FormatLapTime(Course->GetCurrentLapTime()));
	}
	if (Course->GetLastLapTime() > 0.f)
	{
		Text += FString::Printf(TEXT("   Dernier tour %s   Meilleur %s"),
			*FormatLapTime(Course->GetLastLapTime()), *FormatLapTime(Course->GetBestLapTime()));
	}

	const FIkkiHudPaint Paint(*Canvas);
	Paint.Chip(Text, FVector2D(Paint.GetScreenWidth() * 0.5f, FIkkiHudPaint::ScreenMargin), IkkiHudColors::Green, 0.5f);
}
