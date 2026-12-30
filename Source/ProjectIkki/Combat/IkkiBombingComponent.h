#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/IkkiShotSource.h"
#include "Data/IkkiBombingSettings.h"
#include "IkkiBombingComponent.generated.h"

struct FIkkiSkillDefinition;

/**
 * Les deux bombardements du Bombardier. Tant que la compétence est active (UIkkiSkillComponent), chaque tir du lance-missiles
 * devient une salve sans cible : munitions de l'arme + Nombre de la compétence, dégâts + Puissance %.
 * La salve part des deux côtés de l'avion et s'ouvre en petit cône. Aérien : droit devant le nez. Au sol : vers le sol,
 * toujours au même angle, même si l'avion est à l'envers. Chaque projectile est un AIkkiMissile qui explose de son côté.
 * En ligne : le pilote voit sa salve tout de suite ; les autres joueurs la voient aussi. Qui blesse : UIkkiMissileHitComponent.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiBombingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiBombingComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiBombingSettings Settings;

	/** Pilote : tire une salve si un bombardement est actif. Faux sinon : le missile part normalement. */
	bool TryFire();

private:
	UFUNCTION(Server, Reliable)
	void ServerSalvo(uint8 Salvo, FVector_NetQuantize Location, FRotator Rotation);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastSalvo(const FIkkiShotSource& Source, FVector_NetQuantize Location, FRotator Rotation);

	/** Fait apparaître la salve sur cette machine ; Pose = position et rotation de l'avion du pilote au moment du tir. */
	void SpawnSalvo(const FIkkiSkillDefinition& Skill, const FTransform& Pose, const FIkkiShotSource& Source);

	/** Pilote : numéro de la prochaine salve. */
	uint8 NextSalvo = 0;

	const FIkkiSkillDefinition* FindActiveSkill() const;

	/** Axes de la salve au sol : X = chute (cap de l'avion à plat, incliné de GroundAngle vers le bas du monde), Y = côté. */
	FQuat GetGroundAxes(const FTransform& Pose) const;
};
