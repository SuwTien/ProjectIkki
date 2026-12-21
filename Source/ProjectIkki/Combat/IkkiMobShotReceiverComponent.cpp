#include "Combat/IkkiMobShotReceiverComponent.h"

#include "GameFramework/Pawn.h"
#include "Mobs/IkkiMobAttackComponent.h"

UIkkiMobShotReceiverComponent::UIkkiMobShotReceiverComponent()
{
	SetIsReplicatedByDefault(true);
}

void UIkkiMobShotReceiverComponent::ReportHit(UIkkiMobAttackComponent* Source, int32 ShotId)
{
	if (!Source)
	{
		return;
	}
	if (GetOwner()->HasAuthority())
	{
		Source->ConfirmHit(ShotId, Cast<APawn>(GetOwner()));
	}
	else
	{
		ServerReportHit(Source, ShotId);
	}
}

void UIkkiMobShotReceiverComponent::ServerReportHit_Implementation(UIkkiMobAttackComponent* Source, int32 ShotId)
{
	if (Source)
	{
		Source->ConfirmHit(ShotId, Cast<APawn>(GetOwner()));
	}
}
