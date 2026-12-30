#include "Combat/IkkiMissileHitComponent.h"

#include "Combat/IkkiHealthComponent.h"
#include "Core/IkkiNetLibrary.h"
#include "GameFramework/Pawn.h"
#include "Mastery/IkkiMasteryXpComponent.h"

UIkkiMissileHitComponent::UIkkiMissileHitComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UIkkiMissileHitComponent::ApplyHit(AActor& Target, float Damage, AActor* Shooter, const FIkkiShotSource& Source)
{
	if (Target.IsA<APawn>())
	{
		if (!IkkiNet::IsLocallySimulated(&Target))
		{
			return; // L'avion d'un autre : c'est son écran qui compte.
		}
		if (!Target.HasAuthority())
		{
			if (UIkkiMissileHitComponent* Reporter = Target.FindComponentByClass<UIkkiMissileHitComponent>())
			{
				Reporter->ServerReportHit(Shooter, Damage, Source);
			}
			return;
		}
	}
	Hurt(Target, Damage, Shooter, Source); // Sans effet sur un mob ailleurs que chez le serveur.
}

void UIkkiMissileHitComponent::Hurt(AActor& Target, float Damage, AActor* Shooter, const FIkkiShotSource& Source)
{
	if (UIkkiHealthComponent* Health = Target.FindComponentByClass<UIkkiHealthComponent>())
	{
		UIkkiMasteryXpComponent::ReportMissileHit(Shooter, Target, Source);
		Health->ApplyDamage(Damage, Shooter);
	}
}

void UIkkiMissileHitComponent::ServerReportHit_Implementation(AActor* Shooter, float Damage, const FIkkiShotSource& Source)
{
	Hurt(*GetOwner(), Damage, Shooter, Source);
}
