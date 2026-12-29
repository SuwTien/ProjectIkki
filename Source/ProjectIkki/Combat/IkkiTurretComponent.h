#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiTurretSettings.h"
#include "IkkiTurretComponent.generated.h"

class UIkkiAimComponent;
class UIkkiCameraComponent;
class UIkkiSkillComponent;
class UIkkiTargetableComponent;

/**
 * Mode tourelle du Tank (compétence TOURELLE, qu'on active et désactive) : l'avion se fige en l'air et la souris
 * tourne la vue à 360°. Le vaisseau entier pivote pour viser, à sa vitesse maximale, et tire par l'avant (Ced : pas de canon à part).
 * - En s'activant, la vue reste où elle était, même tournée avec R : c'est le vaisseau qui vient s'aligner dessus.
 * - Une cible près du viseur est accrochée toute seule (ciblée comme avec Maj) : vue et vaisseau la suivent, à cette vitesse maximale.
 * - Forcer à la souris décroche.
 * Ne tourne rien lui-même : UIkkiFlightComponent lit GetNoseRotation(). Tourne chez le pilote ; les autres voient
 * le vaisseau pivoter par les positions reçues, comme le reste du vol.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiTurretComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiTurretComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiTurretSettings Settings;

	/** Vrai si le mode tourelle est en marche, sur toutes les machines. */
	bool IsDeployed() const;

	/** Pareil pour n'importe quel acteur ; faux s'il n'a pas de tourelle. */
	static bool IsTurretOn(const AActor* Actor);

	/** Mouvement brut de la souris depuis la dernière image. */
	void AddAimInput(const FVector2D& MouseDelta);

	/** Direction du nez, que le vol donne au vaisseau, sans roulis. */
	FRotator GetNoseRotation() const { return Nose; }

	/** Vrai si le vaisseau a fini de tourner vers le viseur. */
	bool IsNoseOnView() const;

	/** Vrai si une cible est accrochée (HUD). */
	bool IsTracking() const { return Tracked.IsValid(); }

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void Enter();
	void Leave();
	/** Accroche la cible proche du viseur, ou oublie celle qui est perdue. */
	void UpdateTarget();
	/** Suit la cible accrochée, et la lâche si le joueur force. */
	void UpdateView(float DeltaTime);
	/** Vrai si cette cible peut être accrochée toute seule. */
	bool CanCatch(const AActor& Target) const;
	/** Direction de la vue qui met la cible au centre de l'écran (la caméra est au-dessus de l'avion). */
	FRotator GetViewTo(const UIkkiTargetableComponent& Target) const;
	/** De From vers To sans dépasser la vitesse du vaisseau. */
	FRotator TurnTowards(const FRotator& From, const FRotator& To, float DeltaTime) const;
	FRotator ClampAim(const FRotator& Rotation) const;

	TWeakObjectPtr<UIkkiSkillComponent> Skills;
	TWeakObjectPtr<UIkkiAimComponent> Aim;
	TWeakObjectPtr<UIkkiCameraComponent> Camera;

	bool bWasActive = false;
	/** Vue sans l'effort de la souris contre l'accrochage, puis cet effort (droite, haut), en degrés. */
	FRotator BaseView = FRotator::ZeroRotator;
	FVector2D Effort = FVector2D::ZeroVector;
	FRotator View = FRotator::ZeroRotator;
	FRotator Nose = FRotator::ZeroRotator;

	TWeakObjectPtr<UIkkiTargetableComponent> Tracked;
	/** Cible lâchée en forçant, et l'heure à partir de laquelle elle peut être reprise. */
	TWeakObjectPtr<AActor> Released;
	double ReleasedUntil = 0.0;
};
