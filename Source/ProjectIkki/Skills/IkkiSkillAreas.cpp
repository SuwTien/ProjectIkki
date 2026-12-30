#include "Skills/IkkiSkillComponent.h"

#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Mobs/IkkiMob.h"
#include "Mobs/IkkiMobAttackComponent.h"

// Compétences qui agissent autour de l'avion : le dôme de la tourelle de défense, la provocation.

namespace
{
	/** La défense reçue d'un dôme dure un peu plus que l'intervalle entre deux mises à jour (0,2 s), pour ne pas clignoter. */
	constexpr float SkillDomeShareDuration = 0.6f;
	constexpr float SkillMToCm = 100.f;
}

void UIkkiSkillComponent::TauntMobs(const FIkkiSkillDefinition& Skill)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	const float RangeSquared = FMath::Square(Skill.GetPower() * SkillMToCm);
	for (TActorIterator<AIkkiMob> It(GetWorld()); Pawn && It; ++It)
	{
		UIkkiMobAttackComponent* Attack = It->FindComponentByClass<UIkkiMobAttackComponent>();
		if (Attack && FVector::DistSquared(It->GetActorLocation(), Pawn->GetActorLocation()) <= RangeSquared)
		{
			Attack->Taunt(*Pawn, Skill.Duration);
		}
	}
}

const FIkkiSkillDefinition* UIkkiSkillComponent::FindActiveDome() const
{
	// Chez ceux qu'il protège, l'effet est un simple buff de défense (ReceiveDome).
	const float Now = GetNetTime();
	const FIkkiActiveBuff* Dome = ActiveBuffs.FindByPredicate([Now](const FIkkiActiveBuff& Buff)
	{
		return Buff.Effect == static_cast<uint8>(EIkkiSkillEffect::Dome) && Buff.EndTime > Now;
	});
	return Dome ? FindOwnedSkill(Dome->SkillId) : nullptr;
}

bool UIkkiSkillComponent::IsDomeOn(const AActor* Actor)
{
	const UIkkiSkillComponent* Skills = Actor ? Actor->FindComponentByClass<UIkkiSkillComponent>() : nullptr;
	return Skills && Skills->FindActiveDome() != nullptr;
}

void UIkkiSkillComponent::StopDome()
{
	ActiveBuffs.RemoveAll([](const FIkkiActiveBuff& Buff) { return Buff.Effect == static_cast<uint8>(EIkkiSkillEffect::Dome); });
	RefreshBuffs();
	GetOwner()->ForceNetUpdate();
}

void UIkkiSkillComponent::ShareDome()
{
	const FIkkiSkillDefinition* Dome = FindActiveDome();
	if (!Dome)
	{
		return;
	}
	TArray<AActor*> Allies;
	GatherTargets(EIkkiSkillTarget::Formation, nullptr, Allies);
	const float RangeSquared = FMath::Square(Dome->Count * SkillMToCm);
	for (AActor* Ally : Allies)
	{
		if (Ally != GetOwner() && FVector::DistSquared(Ally->GetActorLocation(), GetOwner()->GetActorLocation()) <= RangeSquared)
		{
			Ally->FindComponentByClass<UIkkiSkillComponent>()->ReceiveDome(*Dome);
		}
	}
}

void UIkkiSkillComponent::ReceiveDome(const FIkkiSkillDefinition& Dome)
{
	const float EndTime = GetNetTime() + SkillDomeShareDuration;
	// Deux dômes ne se cumulent pas : le sien d'abord, sinon le plus fort.
	if (FIkkiActiveBuff* Received = ActiveBuffs.FindByPredicate([&Dome](const FIkkiActiveBuff& Buff) { return Buff.SkillId == Dome.Id; }))
	{
		if (Received->Effect != static_cast<uint8>(EIkkiSkillEffect::Dome))
		{
			Received->Power = FMath::Max(Received->Power, Dome.GetPower());
			Received->EndTime = EndTime;
		}
		return;
	}
	FIkkiActiveBuff& Buff = ActiveBuffs.AddDefaulted_GetRef();
	Buff.SkillId = Dome.Id;
	Buff.SourceId = Dome.Id;
	Buff.Effect = static_cast<uint8>(EIkkiSkillEffect::DefenseBuff);
	Buff.Power = Dome.GetPower();
	Buff.EndTime = EndTime;
	RefreshBuffs();
	GetOwner()->ForceNetUpdate();
}
