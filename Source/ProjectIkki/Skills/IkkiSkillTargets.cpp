#include "Skills/IkkiSkillComponent.h"

#include "Combat/IkkiHealthComponent.h"
#include "Core/IkkiPlayerState.h"
#include "Formation/IkkiFormations.h"
#include "GameFramework/Pawn.h"
#include "Inventory/IkkiLoadoutComponent.h"
#include "Mastery/IkkiMasteryXpComponent.h"
#include "Network/IkkiWarpComponent.h"

// Qui reçoit une compétence (soi, un joueur, toute la formation), et les soins qu'on lui donne.

namespace
{
	/** Portée sur un joueur hors de sa formation, en cm. */
	constexpr float SkillPlayerTargetRange = 200000.f;
	constexpr float SkillTargetMessageDuration = 3.f;

	/** Serveur : dit au joueur visé qui lui lance quoi. */
	void TellTarget(const AActor& Caster, const AActor& Target, const FIkkiSkillDefinition& Skill)
	{
		const APawn* CasterPawn = Cast<APawn>(&Caster);
		const APawn* TargetPawn = Cast<APawn>(&Target);
		if (CasterPawn && CasterPawn->GetPlayerState())
		{
			UIkkiWarpComponent::ShowMessageTo(TargetPawn, FString::Printf(TEXT("%s vous lance %s."), *CasterPawn->GetPlayerState()->GetPlayerName(), *Skill.Name), SkillTargetMessageDuration);
		}
	}
}

bool UIkkiSkillComponent::CanTarget(const AActor& Caster, const AActor& Target, EIkkiSkillTarget Rule)
{
	if (&Caster == &Target)
	{
		return true;
	}
	const APawn* CasterPawn = Cast<APawn>(&Caster);
	const APawn* TargetPawn = Cast<APawn>(&Target);
	const UIkkiHealthComponent* Health = Target.FindComponentByClass<UIkkiHealthComponent>();
	if (Rule == EIkkiSkillTarget::Self || !CasterPawn || !TargetPawn || !Health || Health->IsDead() || !Target.FindComponentByClass<UIkkiSkillComponent>())
	{
		return false;
	}
	if (IkkiFormations::AreTogether(CasterPawn->GetPlayerState<AIkkiPlayerState>(), TargetPawn->GetPlayerState<AIkkiPlayerState>()))
	{
		return true;
	}
	return Rule == EIkkiSkillTarget::Player
		&& FVector::DistSquared(Caster.GetActorLocation(), Target.GetActorLocation()) <= FMath::Square(SkillPlayerTargetRange);
}

void UIkkiSkillComponent::GatherTargets(EIkkiSkillTarget Rule, AActor* Chosen, TArray<AActor*>& OutTargets) const
{
	if (Rule != EIkkiSkillTarget::Formation)
	{
		if (Chosen && CanTarget(*GetOwner(), *Chosen, Rule))
		{
			OutTargets.Add(Chosen);
		}
		return;
	}
	// Soi d'abord, même sans formation, puis chaque membre en vol sur cette map.
	OutTargets.Add(GetOwner());
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const AIkkiPlayerState* Player = Pawn ? Pawn->GetPlayerState<AIkkiPlayerState>() : nullptr;
	for (const AIkkiPlayerState* Member : IkkiFormations::GetFormationOf(Player).Members)
	{
		APawn* MemberPawn = Member->GetPawn();
		if (MemberPawn && MemberPawn != Pawn && CanTarget(*Pawn, *MemberPawn, Rule))
		{
			OutTargets.Add(MemberPawn);
		}
	}
}

void UIkkiSkillComponent::LaunchOn(AActor& Target, const FIkkiSkillDefinition& Skill)
{
	Target.FindComponentByClass<UIkkiSkillComponent>()->Apply(Skill, Skill.Id, *GetOwner());
	if (&Target != GetOwner())
	{
		TellTarget(*GetOwner(), Target, Skill);
		Target.ForceNetUpdate();
	}
}

void UIkkiSkillComponent::ApplyHeal(const FIkkiSkillDefinition& Skill, const AActor& Caster)
{
	UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>();
	if (!Health)
	{
		return;
	}
	// Bonus de soin de l'avion qui lance, et de la maîtrise de son pilote : ils s'additionnent.
	const UIkkiLoadoutComponent* Healer = Caster.FindComponentByClass<UIkkiLoadoutComponent>();
	const float Points = Skill.GetPower(Healer ? Healer->GetShipSheet().Healing : 0.f);
	const float Restored = Skill.Effect == EIkkiSkillEffect::ShieldRepair ? Health->HealHullShield(Points) : Health->Heal(Points);
	if (UIkkiMasteryXpComponent* Mastery = Caster.FindComponentByClass<UIkkiMasteryXpComponent>())
	{
		Mastery->ReportHeal(Skill.Id, Restored);
	}
}
