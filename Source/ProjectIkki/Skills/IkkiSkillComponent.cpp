#include "Skills/IkkiSkillComponent.h"

#include "Combat/IkkiHealthComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Inventory/IkkiLoadoutComponent.h"
#include "Net/UnrealNetwork.h"
#include "Skills/IkkiFluxComponent.h"
#include "Skills/IkkiSkillBar.h"
#include "Skills/IkkiSkillCatalog.h"

namespace
{
	/** Le serveur range les buffs finis quelques fois par seconde. */
	constexpr float SkillRefreshInterval = 0.2f;
	/** Plafonds : jamais invincible ni intouchable. */
	constexpr float SkillMaxDamageReduction = 0.85f;
	constexpr float SkillMaxEvasion = 0.9f;
}

UIkkiSkillComponent::UIkkiSkillComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UIkkiSkillComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UIkkiSkillComponent, ActiveBuffs);
	DOREPLIFETIME_CONDITION(UIkkiSkillComponent, Cooldowns, COND_OwnerOnly);
}

void UIkkiSkillComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetOwner()->HasAuthority())
	{
		if (UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>())
		{
			Health->OnDeath.AddUObject(this, &UIkkiSkillComponent::HandleDeath);
		}
	}
}

float UIkkiSkillComponent::GetNetTime() const
{
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	return static_cast<float>(GameState ? GameState->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds());
}

void UIkkiSkillComponent::UseSlot(int32 Index)
{
	const UIkkiLoadoutComponent* Loadout = GetOwner()->FindComponentByClass<UIkkiLoadoutComponent>();
	UIkkiSkillBar* Bar = GetWorld()->GetGameInstance()->GetSubsystem<UIkkiSkillBar>();
	if (!Loadout || !Bar || !Loadout->GetAircraftClass())
	{
		return;
	}
	const FName SkillId = Bar->GetSlot(Loadout->GetAircraftClass(), Index);
	float Unused;
	if (SkillId.IsNone() || GetCooldownLeft(SkillId, Unused) > 0.f)
	{
		return;
	}
	if (GetOwner()->HasAuthority())
	{
		TryUseSkill(SkillId);
	}
	else
	{
		ServerUseSkill(SkillId);
	}
}

void UIkkiSkillComponent::ServerUseSkill_Implementation(FName SkillId)
{
	TryUseSkill(SkillId);
}

void UIkkiSkillComponent::TryUseSkill(FName SkillId)
{
	const UIkkiSkillCatalog* Catalog = GetWorld()->GetGameInstance()->GetSubsystem<UIkkiSkillCatalog>();
	const UIkkiLoadoutComponent* Loadout = GetOwner()->FindComponentByClass<UIkkiLoadoutComponent>();
	const UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>();
	// La compétence au rang acheté (pas achetée : rien).
	const int32 Rank = Loadout ? Loadout->GetSkillRank(SkillId) : 0;
	const FIkkiSkillDefinition* Skill = Catalog && Rank > 0 ? Catalog->FindRank(SkillId, Rank) : nullptr;
	float Unused;
	if (!Skill || !Loadout || !Skill->FitsClass(Loadout->GetAircraftClass()) || (Health && Health->IsDead()) || GetCooldownLeft(SkillId, Unused) > 0.f)
	{
		return;
	}
	// Chaque lancement coûte du Flux.
	UIkkiFluxComponent* FluxGauge = GetOwner()->FindComponentByClass<UIkkiFluxComponent>();
	if (FluxGauge && !FluxGauge->TryConsume(Skill->FluxCost))
	{
		return;
	}
	Apply(*Skill, Skill->Id);

	const float Now = GetNetTime();
	Cooldowns.RemoveAll([SkillId](const FIkkiSkillCooldown& Cooldown) { return Cooldown.SkillId == SkillId; });
	FIkkiSkillCooldown& Cooldown = Cooldowns.AddDefaulted_GetRef();
	Cooldown.SkillId = SkillId;
	Cooldown.ReadyTime = Now + Skill->Cooldown;
	Cooldown.Duration = Skill->Cooldown;
	GetOwner()->ForceNetUpdate();
}

void UIkkiSkillComponent::Apply(const FIkkiSkillDefinition& Skill, FName SourceId, bool bFromGroup)
{
	UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>();
	if (Skill.Effect == EIkkiSkillEffect::Group)
	{
		// Chaque compétence du groupe, au rang acheté (pas achetée : sautée) ; pas de groupe dans un groupe.
		const UIkkiSkillCatalog* Catalog = GetWorld()->GetGameInstance()->GetSubsystem<UIkkiSkillCatalog>();
		const UIkkiLoadoutComponent* Loadout = GetOwner()->FindComponentByClass<UIkkiLoadoutComponent>();
		for (const FName& PartId : Skill.GroupParts)
		{
			const int32 PartRank = Loadout ? Loadout->GetSkillRank(PartId) : 0;
			const FIkkiSkillDefinition* Part = Catalog && !bFromGroup && PartRank > 0 ? Catalog->FindRank(PartId, PartRank) : nullptr;
			if (Part && Part->Effect != EIkkiSkillEffect::Group)
			{
				FIkkiSkillDefinition Launched = *Part;
				Launched.Duration = Skill.Duration > 0.f ? Skill.Duration : Part->Duration;
				Apply(Launched, SourceId, true);
			}
		}
		return;
	}
	if (Skill.Effect == EIkkiSkillEffect::Repair)
	{
		if (Health)
		{
			Health->Heal(Skill.Power);
		}
		return;
	}
	// Buff : relancé, il repart pour toute sa durée (pas de cumul de la même compétence).
	ActiveBuffs.RemoveAll([&Skill](const FIkkiActiveBuff& Buff) { return Buff.SkillId == Skill.Id; });
	FIkkiActiveBuff& Buff = ActiveBuffs.AddDefaulted_GetRef();
	Buff.SkillId = Skill.Id;
	Buff.SourceId = SourceId;
	Buff.Effect = static_cast<uint8>(Skill.Effect);
	Buff.Power = Skill.Power;
	Buff.EndTime = GetNetTime() + Skill.Duration;
	if (Skill.Effect == EIkkiSkillEffect::Shield && Health)
	{
		Health->SetShield(Skill.Power);
	}
	RefreshBuffs();
}

void UIkkiSkillComponent::HandleDeath(AActor* DeadActor)
{
	ClearBuffs();
}

void UIkkiSkillComponent::ClearBuffs()
{
	ActiveBuffs.Reset();
	RefreshBuffs();
}

void UIkkiSkillComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	RefreshTime -= DeltaTime;
	if (RefreshTime <= 0.f)
	{
		RefreshTime = SkillRefreshInterval;
		RefreshBuffs();
	}
}

void UIkkiSkillComponent::RefreshBuffs()
{
	const float Now = GetNetTime();
	const int32 Removed = ActiveBuffs.RemoveAll([Now](const FIkkiActiveBuff& Buff) { return Buff.EndTime <= Now; });
	Cooldowns.RemoveAll([Now](const FIkkiSkillCooldown& Cooldown) { return Cooldown.ReadyTime <= Now; });

	UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>();
	if (Health)
	{
		Health->SetDamageTakenFactor(ComputeStats().DamageTakenFactor);
		const bool bShieldBuff = ActiveBuffs.ContainsByPredicate([](const FIkkiActiveBuff& Buff) { return Buff.Effect == static_cast<uint8>(EIkkiSkillEffect::Shield); });
		if (!bShieldBuff)
		{
			Health->SetShield(0.f);
		}
	}
	if (Removed > 0)
	{
		GetOwner()->ForceNetUpdate();
	}
}

FIkkiBuffStats UIkkiSkillComponent::ComputeStats() const
{
	FIkkiBuffStats Stats;
	const float Now = GetNetTime();
	// Points placés (progression), puis buffs en cours.
	const UIkkiLoadoutComponent* Loadout = GetOwner()->FindComponentByClass<UIkkiLoadoutComponent>();
	float Attack = Loadout ? Loadout->GetStatValue(EIkkiStat::Attack) : 0.f;
	float Defense = Loadout ? Loadout->GetStatValue(EIkkiStat::Defense) : 0.f;
	float Evasion = Loadout ? Loadout->GetStatValue(EIkkiStat::Evasion) : 0.f;
	for (const FIkkiActiveBuff& Buff : ActiveBuffs)
	{
		if (Buff.EndTime <= Now)
		{
			continue;
		}
		switch (static_cast<EIkkiSkillEffect>(Buff.Effect))
		{
		case EIkkiSkillEffect::AttackBuff: Attack += Buff.Power; break;
		case EIkkiSkillEffect::DefenseBuff: Defense += Buff.Power; break;
		case EIkkiSkillEffect::EvasionBuff: Evasion += Buff.Power; break;
		case EIkkiSkillEffect::MultiMissile: Stats.MissilesPerShot = FMath::Max(Stats.MissilesPerShot, FMath::RoundToInt(Buff.Power)); break;
		default: break;
		}
	}
	Stats.DamageFactor = 1.f + Attack / 100.f;
	Stats.DamageTakenFactor = 1.f - FMath::Min(SkillMaxDamageReduction, Defense / 100.f);
	Stats.EvasionChance = FMath::Min(SkillMaxEvasion, Evasion / 100.f);
	return Stats;
}

FIkkiBuffStats UIkkiSkillComponent::GetBuffStats(const AActor* Actor)
{
	const UIkkiSkillComponent* Skills = Actor ? Actor->FindComponentByClass<UIkkiSkillComponent>() : nullptr;
	return Skills ? Skills->ComputeStats() : FIkkiBuffStats();
}

float UIkkiSkillComponent::GetCooldownLeft(FName SkillId, float& OutDuration) const
{
	OutDuration = 0.f;
	for (const FIkkiSkillCooldown& Cooldown : Cooldowns)
	{
		if (Cooldown.SkillId == SkillId)
		{
			OutDuration = Cooldown.Duration;
			return FMath::Max(0.f, Cooldown.ReadyTime - GetNetTime());
		}
	}
	return 0.f;
}

float UIkkiSkillComponent::GetBuffTimeLeft(FName SkillId) const
{
	for (const FIkkiActiveBuff& Buff : ActiveBuffs)
	{
		if (Buff.SkillId == SkillId || Buff.SourceId == SkillId)
		{
			return FMath::Max(0.f, Buff.EndTime - GetNetTime());
		}
	}
	return 0.f;
}
