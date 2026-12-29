#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiBombingSettings.h"
#include "IkkiBombingComponent.generated.h"

struct FIkkiSkillDefinition;

/**
 * Les deux bombardements du Bombardier : une salve lâchée d'un coup, côte à côte, sans cible.
 * Aérien : tout droit devant le nez. Au sol : vers le sol, toujours au même angle, même si l'avion est à l'envers.
 * La salve part du missile monté : ses munitions + Nombre de la compétence, ses dégâts + Puissance %.
 * Chaque projectile est un AIkkiMissile explosif, qui explose de son côté. Aucun missile de la réserve n'est dépensé, seulement du Flux.
 * En ligne : le serveur lance, chaque machine montre la salve ; seules les explosions du serveur blessent.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiBombingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiBombingComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiBombingSettings Settings;

	/** Serveur : lance la salve de cette compétence. */
	void Launch(const FIkkiSkillDefinition& Skill);

private:
	UFUNCTION(NetMulticast, Reliable)
	void MulticastSalvo(bool bGround, uint8 Count, float Damage, FVector_NetQuantize Start, FVector_NetQuantizeNormal Direction, FVector_NetQuantizeNormal Side);

	/** Direction de chute : le cap de l'avion à plat, incliné de GroundAngle vers le bas du monde. */
	FVector GetGroundDirection(FVector& OutSide) const;
};
