#include "UI/IkkiHUD.h"

#include "Camera/PlayerCameraManager.h"
#include "CanvasItem.h"
#include "Combat/IkkiAimComponent.h"
#include "Combat/IkkiTargetableComponent.h"
#include "Core/IkkiPlayerState.h"
#include "Engine/Canvas.h"
#include "Engine/GameInstance.h"
#include "Fonts/FontMeasure.h"
#include "Formation/IkkiFormations.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Rendering/SlateRenderer.h"
#include "UI/Kit/IkkiUiStyle.h"
#include "UI/NameTags/IkkiNameTagComponent.h"
#include "UI/NameTags/IkkiNameTagRules.h"

// Noms au-dessus des joueurs et des mobs, en ville comme en vol. Tailles et couleurs : UIkkiNameTagRules.

namespace
{
	/** Écart minimal entre le centre et le nom, en pixels : au-dessus du carré, ou du triangle de la cible verrouillée. */
	constexpr float NameTagClearance = 24.f;
	constexpr float NameTagLockedClearance = 56.f;
	/** Le nom s'efface sur la dernière partie de sa distance maximale. */
	constexpr float NameTagFadeStart = 0.7f;
	/** Les tailles du tableau sont données pour cette hauteur d'écran. */
	constexpr float NameTagReferenceHeight = 1080.f;
}

void AIkkiHUD::DrawNameTags(const APawn& ViewedPawn)
{
	const UIkkiNameTagRules* Rules = GetGameInstance() ? GetGameInstance()->GetSubsystem<UIkkiNameTagRules>() : nullptr;
	if (!Rules)
	{
		return;
	}
	const FVector Eye = PlayerOwner->PlayerCameraManager->GetCameraLocation();
	const AIkkiPlayerState* Own = PlayerOwner->GetPlayerState<AIkkiPlayerState>();
	const UIkkiNameTagComponent* OwnTag = ViewedPawn.FindComponentByClass<UIkkiNameTagComponent>();
	const int32 OwnLevel = OwnTag ? OwnTag->GetLevel() : 0;
	const UIkkiAimComponent* Aim = ViewedPawn.FindComponentByClass<UIkkiAimComponent>();
	const UIkkiTargetableComponent* Locked = Aim ? Aim->GetLockedTarget() : nullptr;

	TArray<const UIkkiNameTagComponent*> VisibleTags;
	UIkkiNameTagComponent::GetAll(GetWorld(), VisibleTags);
	for (const UIkkiNameTagComponent* Tag : VisibleTags)
	{
		const AActor* Bearer = Tag->GetOwner();
		if (Bearer == &ViewedPawn)
		{
			continue; // Pas son propre nom.
		}
		const AIkkiPlayerState* Player = Tag->GetPlayer();
		const bool bTogether = Player && IkkiFormations::AreTogether(Own, Player);
		const bool bLocked = Locked && Locked->GetOwner() == Bearer;
		const FIkkiNameTagSettings& Settings = Rules->GetSettings(Tag->GetKind());
		const float Distance = FVector::Dist(Eye, Bearer->GetActorLocation());
		FVector2D Center;
		if ((Distance > Settings.MaxDistance && !bTogether && !bLocked) || !ProjectIfInFront(Bearer->GetActorLocation(), Center))
		{
			continue;
		}

		// Joueur : blanc (Ced). Quand les nations existeront : rouge pour ceux de l'autre nation, ici.
		FLinearColor Color = FLinearColor::White;
		if (!Player && Tag->GetLevel() > 0)
		{
			Color = Rules->GetLevelColor(Tag->GetLevel() - OwnLevel);
		}
		if (!bTogether && !bLocked)
		{
			Color.A = 1.f - FMath::Clamp(FMath::GetRangePct(Settings.MaxDistance * NameTagFadeStart, Settings.MaxDistance, Distance), 0.f, 1.f);
		}

		// Toujours vers le haut de l'écran, même caméra penchée ou à l'envers.
		const float Height = Settings.Height * Bearer->GetActorScale3D().Z;
		const float Rise = AngleToScreenRadius(FMath::RadiansToDegrees(FMath::Atan2(Height, FMath::Max(Distance, 1.f))));
		const FVector2D Bottom = Center - FVector2D(0.f, FMath::Max(Rise, bLocked ? NameTagLockedClearance : NameTagClearance));

		const float Size = FMath::GetMappedRangeValueClamped(FVector2D(Settings.NearDistance, Settings.FarDistance),
			FVector2D(Settings.NearSize, Settings.FarSize), Distance);
		DrawNameTag(Tag->GetText(), Bottom, Color, Size);
	}
}

void AIkkiHUD::DrawNameTag(const FString& Text, const FVector2D& Bottom, const FLinearColor& Color, float Size)
{
	if (Text.IsEmpty() || Color.A <= 0.f)
	{
		return;
	}
	// Police des menus, nette à toutes les tailles (celle du HUD est une image qu'on étire).
	FSlateFontInfo Font = IkkiUiStyle::BodyFont();
	Font.Size = FMath::RoundToInt(Size * Canvas->ClipY / NameTagReferenceHeight);
	const FVector2D Extent(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font));

	FCanvasTextItem Item(FVector2D(Bottom.X - Extent.X * 0.5f, Bottom.Y - Extent.Y), FText::FromString(Text), Font, Color);
	Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.8f * Color.A));
	Canvas->DrawItem(Item);
}
