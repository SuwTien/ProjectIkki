#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiManeuverSettings.h"
#include "IkkiManeuverComponent.generated.h"

struct FIkkiSkillDefinition;

/**
 * Manœuvres lancées par une compétence : volte-face (demi-tour) et saut arrière (grand recul, puis l'avion repart).
 * Ne déplace rien lui-même : UIkkiFlightComponent lit GetTurnStep(), IsJumpingBack() et GetBackSpeed().
 * Ne tourne que chez le pilote ; les autres voient le mouvement par les positions reçues, comme le reste du vol.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiManeuverComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiManeuverComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiManeuverSettings Settings;

	/** Faux si une manœuvre vient d'être lancée. */
	bool CanStart() const;

	/** Lance la manœuvre de cette compétence et se décroche du chef de formation. */
	void Start(const FIkkiSkillDefinition& Skill);

	/** Rotation de cette image autour du haut de l'avion, en degrés (0 = pas de volte-face). */
	float GetTurnStep() const { return TurnStep; }

	/** Vrai si l'avion recule à cette image. */
	bool IsJumpingBack() const { return bJumpStep; }

	/** Vitesse du recul à cette image, en cm/s. */
	float GetBackSpeed() const { return BackSpeed; }

	/** Arrête la manœuvre en cours (choc, réapparition). */
	void StopManeuver();

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	enum class EManeuver : uint8 { None, HalfTurn, BackJump };

	/** La caméra colle à l'avion pendant le recul, sinon il passerait derrière elle. */
	void SetCameraTight(bool bTight) const;

	EManeuver Current = EManeuver::None;
	float Elapsed = 0.f;
	float Duration = 0.f;
	/** Recul total du saut, en cm. */
	float JumpDistance = 0.f;
	double LastStartTime = -1000.0;

	float TurnStep = 0.f;
	bool bJumpStep = false;
	float BackSpeed = 0.f;
};
