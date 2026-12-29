#include "Combat/IkkiMissileHitComponent.h"

#include "Combat/IkkiHealthComponent.h"
#include "Core/IkkiNetLibrary.h"
#include "GameFramework/Pawn.h"

UIkkiMissileHitComponent::UIkkiMissileHitComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UIkkiMissileHitComponent::ApplyHit(AActor& Target, float Damage, AActor* Shooter)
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
				Reporter->ServerReportHit(Shooter, Damage);
			}
			return;
		}
	}
	if (UIkkiHealthComponent* Health = Target.FindComponentByClass<UIkkiHealthComponent>())
	{
		Health->ApplyDamage(Damage, Shooter); // Sans effet sur un mob ailleurs que chez le serveur.
	}
}

void UIkkiMissileHitComponent::ServerReportHit_Implementation(AActor* Shooter, float Damage)
{
	if (UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>())
	{
		Health->ApplyDamage(Damage, Shooter);
	}
}
