#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiMobShotReceiverComponent.generated.h"

class UIkkiMobAttackComponent;

/**
 * Sur l'avion : la machine du pilote annonce au serveur qu'un tir de mob l'a touché (le serveur vérifie
 * que ce tir le visait bien et ne l'a pas déjà touché, puis retire la vie).
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiMobShotReceiverComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiMobShotReceiverComponent();

	/** Machine du pilote : ce tir m'a touché. */
	void ReportHit(UIkkiMobAttackComponent* Source, int32 ShotId);

private:
	UFUNCTION(Server, Reliable)
	void ServerReportHit(UIkkiMobAttackComponent* Source, int32 ShotId);
};
