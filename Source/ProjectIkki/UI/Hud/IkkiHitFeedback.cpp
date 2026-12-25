#include "UI/Hud/IkkiHitFeedback.h"

#include "Combat/IkkiHealthComponent.h"
#include "GameFramework/Pawn.h"
#include "Supply/IkkiConditionComponent.h"

namespace
{
	/** Durée d'affichage d'un coup, en secondes. */
	constexpr float HitFeedbackDuration = 1.2f;
	/** Part de vie par seconde rattrapée par la traînée. */
	constexpr float HitTrailingSpeed = 0.35f;
}

void FIkkiHitFeedback::Update(const APawn& ViewedPawn, const UIkkiHealthComponent& Health, float DeltaSeconds)
{
	const float Ratio = Health.GetHealthRatio();
	const UIkkiConditionComponent* Condition = ViewedPawn.FindComponentByClass<UIkkiConditionComponent>();
	const bool bRestored = Condition && Condition->IsRestored();
	// Autre avion, autre blindage ou usure reprise en arrivant : on repart de zéro, ce n'est pas un coup.
	if (!bWasRestored || Pawn.Get() != &ViewedPawn || LastMaxHealth != Health.MaxHealth)
	{
		Pawn = &ViewedPawn;
		Strength = 0.f;
		HealthPoints = 0.f;
		ShieldPoints = 0.f;
		TrailingRatio = Ratio;
	}
	else
	{
		Strength = FMath::Max(0.f, Strength - DeltaSeconds / HitFeedbackDuration);
		const float HealthLoss = FMath::Max(0.f, LastHealth - Health.GetHealth());
		// La compétence Bouclier qui tombe à zéro sans rien toucher d'autre, c'est sa durée qui est finie.
		const float HullRatio = Health.GetHullShieldRatio();
		const bool bShieldHit = LastShield > Health.GetShield() && (HealthLoss > 0.f || HullRatio < LastHullRatio || Health.GetSkillShield() > 0.f);
		if (HealthLoss > 0.f || bShieldHit)
		{
			// Coups rapprochés : leurs points s'additionnent.
			const float Kept = Strength > 0.f ? 1.f : 0.f;
			HealthPoints = HealthPoints * Kept + HealthLoss;
			ShieldPoints = ShieldPoints * Kept + (bShieldHit ? LastShield - Health.GetShield() : 0.f);
			Strength = 1.f;
		}
		TrailingRatio = FMath::Max(Ratio, TrailingRatio - HitTrailingSpeed * DeltaSeconds);
	}
	bWasRestored = bRestored;
	LastHealth = Health.GetHealth();
	LastShield = Health.GetShield();
	LastHullRatio = Health.GetHullShieldRatio();
	LastMaxHealth = Health.MaxHealth;
}
