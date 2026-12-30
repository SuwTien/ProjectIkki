#include "UI/IkkiHUD.h"

#include "EngineUtils.h"
#include "Flight/IkkiAircraftPawn.h"
#include "Skills/IkkiSkillComponent.h"

// Zones autour des avions : le dôme de la tourelle de défense.

namespace
{
	constexpr int32 HudDomeSegments = 48;
	constexpr float HudDomeOpacity = 0.55f;
}

void AIkkiHUD::DrawDomes()
{
	for (TActorIterator<AIkkiAircraftPawn> It(GetWorld()); It; ++It)
	{
		const UIkkiSkillComponent* Skills = It->FindComponentByClass<UIkkiSkillComponent>();
		const FIkkiSkillDefinition* Dome = Skills && !It->IsHidden() ? Skills->FindActiveDome() : nullptr;
		if (!Dome)
		{
			continue;
		}
		const FVector Center = It->GetActorLocation();
		const float Radius = Dome->Count * 100.f; // m en cm
		const FLinearColor Color = Dome->Color.CopyWithNewOpacity(HudDomeOpacity);
		auto DrawRing = [&](const FVector& AxisA, const FVector& AxisB)
		{
			FVector Previous = Center + AxisA * Radius;
			for (int32 Index = 1; Index <= HudDomeSegments; ++Index)
			{
				const float Angle = UE_TWO_PI * Index / HudDomeSegments;
				const FVector Point = Center + (AxisA * FMath::Cos(Angle) + AxisB * FMath::Sin(Angle)) * Radius;
				DrawWorldLine(Previous, Point, Color, 2.f);
				Previous = Point;
			}
		};
		DrawRing(FVector::ForwardVector, FVector::RightVector);
		DrawRing(FVector::ForwardVector, FVector::UpVector);
		DrawRing(FVector::RightVector, FVector::UpVector);
	}
}
