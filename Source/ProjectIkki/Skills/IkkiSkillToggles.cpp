#include "Skills/IkkiSkillComponent.h"

#include "GameFramework/Actor.h"
#include "Skills/IkkiFluxComponent.h"

// Compétences qu'on active et désactive avec leur touche (FIkkiSkillDefinition::IsToggle) : du Flux part chaque seconde tant qu'elles sont actives.

namespace
{
	/** Heure de fin d'un effet sans durée : jamais atteinte. */
	constexpr float SkillToggleEndTime = 1.e9f;
}

bool UIkkiSkillComponent::IsToggledOn(FName SkillId) const
{
	const FIkkiSkillDefinition* Skill = FindOwnedSkill(SkillId);
	return Skill && Skill->IsToggle() && ActiveBuffs.ContainsByPredicate([SkillId](const FIkkiActiveBuff& Buff) { return Buff.SkillId == SkillId; });
}

const FIkkiSkillDefinition* UIkkiSkillComponent::FindActiveBombing() const
{
	return FindActive([](const FIkkiSkillDefinition& Skill) { return Skill.IsBombing(); });
}

const FIkkiSkillDefinition* UIkkiSkillComponent::FindActiveTurret() const
{
	return FindActive([](const FIkkiSkillDefinition& Skill) { return Skill.Effect == EIkkiSkillEffect::Turret; });
}

bool UIkkiSkillComponent::IsReverseOn() const
{
	return FindActive([](const FIkkiSkillDefinition& Skill) { return Skill.Effect == EIkkiSkillEffect::Reverse; }) != nullptr;
}

bool UIkkiSkillComponent::IsFreeRollOn() const
{
	return FindActive([](const FIkkiSkillDefinition& Skill) { return Skill.Effect == EIkkiSkillEffect::FreeRolls; }) != nullptr;
}

const FIkkiSkillDefinition* UIkkiSkillComponent::FindActive(TFunctionRef<bool(const FIkkiSkillDefinition&)> Fits) const
{
	for (const FIkkiActiveBuff& Buff : ActiveBuffs)
	{
		const FIkkiSkillDefinition* Skill = FindOwnedSkill(Buff.SkillId);
		if (Skill && Fits(*Skill))
		{
			return Skill;
		}
	}
	return nullptr;
}

bool UIkkiSkillComponent::CanToggle(const FIkkiSkillDefinition& Skill) const
{
	const UIkkiFluxComponent* FluxGauge = GetOwner()->FindComponentByClass<UIkkiFluxComponent>();
	return IsToggledOn(Skill.Id) || !FluxGauge || FluxGauge->GetFlux() >= Skill.FluxCost;
}

bool UIkkiSkillComponent::Toggle(const FIkkiSkillDefinition& Skill)
{
	if (!CanToggle(Skill))
	{
		return false;
	}
	const bool bWasOn = IsToggledOn(Skill.Id);
	// Un seul bombardement à la fois : l'autre s'arrête.
	ActiveBuffs.RemoveAll([this, &Skill](const FIkkiActiveBuff& Buff)
	{
		const FIkkiSkillDefinition* Other = FindOwnedSkill(Buff.SkillId);
		return Buff.SkillId == Skill.Id || (Skill.IsBombing() && Other && Other->IsBombing());
	});
	if (!bWasOn)
	{
		FIkkiActiveBuff& Buff = ActiveBuffs.AddDefaulted_GetRef();
		Buff.SkillId = Skill.Id;
		Buff.SourceId = Skill.Id;
		Buff.Effect = static_cast<uint8>(Skill.Effect);
		Buff.Power = Skill.Power;
		Buff.EndTime = SkillToggleEndTime;
	}
	GetOwner()->ForceNetUpdate();
	return true;
}

void UIkkiSkillComponent::DrainToggles(float Seconds)
{
	UIkkiFluxComponent* FluxGauge = GetOwner()->FindComponentByClass<UIkkiFluxComponent>();
	const int32 Removed = ActiveBuffs.RemoveAll([this, FluxGauge, Seconds](const FIkkiActiveBuff& Buff)
	{
		if (Buff.EndTime < SkillToggleEndTime)
		{
			return false;
		}
		// Plus assez de Flux, ou avion changé : elle s'arrête toute seule.
		const FIkkiSkillDefinition* Skill = FindOwnedSkill(Buff.SkillId);
		return !Skill || (FluxGauge && !FluxGauge->TryConsume(Skill->FluxCost * Seconds));
	});
	if (Removed > 0)
	{
		GetOwner()->ForceNetUpdate();
	}
}
