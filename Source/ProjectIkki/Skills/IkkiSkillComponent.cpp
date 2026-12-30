#include "Skills/IkkiSkillComponent.h"

#include "GameFramework/PlayerController.h"
#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiMineLayerComponent.h"
#include "Combat/IkkiTurretComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Flight/IkkiLandingComponent.h"
#include "Flight/IkkiManeuverComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "Inventory/IkkiLoadoutComponent.h"
#include "Mastery/IkkiMasteryXpComponent.h"
#include "Net/UnrealNetwork.h"
#include "Progression/IkkiProgressionRules.h"
#include "Skills/IkkiFluxComponent.h"
#include "Skills/IkkiSkillBar.h"

namespace
{
	/** Le serveur range les buffs finis quelques fois par seconde. */
	constexpr float SkillRefreshInterval = 0.2f;
	/** Une Rafale mal réglée dans le tableau ne rend jamais le tir continu. */
	constexpr float SkillMinIntervalFactor = 0.1f;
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

const FIkkiSkillDefinition* UIkkiSkillComponent::FindOwnedSkill(FName SkillId) const
{
	const UIkkiLoadoutComponent* Loadout = GetOwner()->FindComponentByClass<UIkkiLoadoutComponent>();
	return Loadout ? Loadout->FindSkill(SkillId) : nullptr;
}

const FIkkiSkillDefinition* UIkkiSkillComponent::FindReadySlotSkill(int32 Index) const
{
	const UIkkiLoadoutComponent* Loadout = GetOwner()->FindComponentByClass<UIkkiLoadoutComponent>();
	UIkkiSkillBar* Bar = GetWorld()->GetGameInstance()->GetSubsystem<UIkkiSkillBar>();
	if (!Loadout || !Bar || Loadout->GetAircraftClasses().IsEmpty())
	{
		return nullptr;
	}
	const FName SkillId = Bar->GetSlot(Loadout->GetAircraftClasses(), Index);
	float Unused;
	const FIkkiSkillDefinition* Skill = !SkillId.IsNone() ? FindOwnedSkill(SkillId) : nullptr;
	if (Skill && Skill->Effect == EIkkiSkillEffect::Dome && FindActiveDome())
	{
		return Skill; // Deuxième appui : il l'arrête, même en recharge.
	}
	if (Skill && GetCooldownLeft(SkillId, Unused) > 0.f)
	{
		return nullptr;
	}
	if (Skill && Skill->IsToggle())
	{
		return CanToggle(*Skill) ? Skill : nullptr;
	}
	const UIkkiFluxComponent* FluxGauge = GetOwner()->FindComponentByClass<UIkkiFluxComponent>();
	return Skill && (!FluxGauge || FluxGauge->GetFlux() >= Skill->FluxCost) ? Skill : nullptr;
}

void UIkkiSkillComponent::UseSkill(FName SkillId, AActor* Target)
{
	// Une manœuvre se fait ici, chez le pilote, sans attendre la réponse du serveur : elle sert à esquiver.
	const FIkkiSkillDefinition* Skill = FindOwnedSkill(SkillId);
	UIkkiManeuverComponent* Maneuver = Skill && Skill->IsManeuver() ? GetOwner()->FindComponentByClass<UIkkiManeuverComponent>() : nullptr;
	const UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>();
	if (Maneuver && (!Maneuver->CanStart() || UIkkiTurretComponent::IsTurretOn(GetOwner()) || IsDomeOn(GetOwner())
		|| UIkkiLandingComponent::IsLanding(GetOwner()) || (Health && Health->IsDead())))
	{
		return;
	}
	if (GetOwner()->HasAuthority())
	{
		if (!TryUseSkill(SkillId, Target))
		{
			return;
		}
	}
	else
	{
		ServerUseSkill(SkillId, Target);
	}
	if (Maneuver)
	{
		Maneuver->Start(*Skill);
	}
}

void UIkkiSkillComponent::ServerUseSkill_Implementation(FName SkillId, AActor* Target)
{
	TryUseSkill(SkillId, Target);
}

bool UIkkiSkillComponent::TryUseSkill(FName SkillId, AActor* Target)
{
	// La compétence au rang acheté (pas achetée : rien).
	const FIkkiSkillDefinition* Skill = FindOwnedSkill(SkillId);
	const UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>();
	float Unused;
	if (Skill && Skill->Effect == EIkkiSkillEffect::Dome && FindActiveDome())
	{
		StopDome();
		return true;
	}
	if (!Skill || (Health && Health->IsDead()) || GetCooldownLeft(SkillId, Unused) > 0.f)
	{
		return false;
	}
	if (Skill->IsToggle())
	{
		return Toggle(*Skill);
	}
	if (Skill->Effect == EIkkiSkillEffect::Mines && UIkkiLandingComponent::AreWeaponsOff(GetOwner()))
	{
		return false; // Posé : armes coupées.
	}
	// Cible partie, abattue ou trop loin entre-temps : rien n'est dépensé.
	TArray<AActor*> Targets;
	GatherTargets(Skill->Target, Target, Targets);
	if (Targets.IsEmpty())
	{
		return false;
	}
	// Chaque lancement coûte du Flux.
	UIkkiFluxComponent* FluxGauge = GetOwner()->FindComponentByClass<UIkkiFluxComponent>();
	if (FluxGauge && !FluxGauge->TryConsume(Skill->FluxCost))
	{
		return false;
	}
	for (AActor* Receiver : Targets)
	{
		LaunchOn(*Receiver, *Skill);
	}
	if (UIkkiMasteryXpComponent* Mastery = GetOwner()->FindComponentByClass<UIkkiMasteryXpComponent>())
	{
		Mastery->ReportSkillUse(*Skill);
	}

	const float Now = GetNetTime();
	Cooldowns.RemoveAll([SkillId](const FIkkiSkillCooldown& Cooldown) { return Cooldown.SkillId == SkillId; });
	FIkkiSkillCooldown& Cooldown = Cooldowns.AddDefaulted_GetRef();
	Cooldown.SkillId = SkillId;
	Cooldown.ReadyTime = Now + Skill->Cooldown;
	Cooldown.Duration = Skill->Cooldown;
	GetOwner()->ForceNetUpdate();
	return true;
}

void UIkkiSkillComponent::Apply(const FIkkiSkillDefinition& Skill, FName SourceId, const AActor& Caster, bool bFromGroup)
{
	UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>();
	if (Skill.Effect == EIkkiSkillEffect::Group)
	{
		// Chaque compétence du groupe, au rang acheté (pas achetée : sautée) ; pas de groupe dans un groupe.
		const UIkkiLoadoutComponent* Loadout = Caster.FindComponentByClass<UIkkiLoadoutComponent>();
		for (const FName& PartId : Skill.GroupParts)
		{
			const FIkkiSkillDefinition* Part = Loadout && !bFromGroup ? Loadout->FindSkill(PartId) : nullptr;
			if (Part && Part->Effect != EIkkiSkillEffect::Group)
			{
				FIkkiSkillDefinition Launched = *Part;
				Launched.Duration = Skill.Duration > 0.f ? Skill.Duration : Part->Duration;
				Apply(Launched, SourceId, Caster, true);
			}
		}
		return;
	}
	if (Skill.IsManeuver())
	{
		return; // Le mouvement est fait par la machine du pilote (UseSkill).
	}
	if (Skill.IsToggle())
	{
		return; // S'active avec sa touche seulement (Toggle), pas par un groupe.
	}
	if (Skill.IsHeal())
	{
		ApplyHeal(Skill, Caster);
		return;
	}
	if (Skill.Effect == EIkkiSkillEffect::FluxGift)
	{
		if (UIkkiFluxComponent* FluxGauge = GetOwner()->FindComponentByClass<UIkkiFluxComponent>())
		{
			FluxGauge->Give(Skill.GetPower());
		}
		return;
	}
	if (Skill.Effect == EIkkiSkillEffect::Mines)
	{
		if (UIkkiMineLayerComponent* MineLayer = GetOwner()->FindComponentByClass<UIkkiMineLayerComponent>())
		{
			MineLayer->Lay(Skill);
		}
		return;
	}
	if (Skill.Effect == EIkkiSkillEffect::Taunt)
	{
		TauntMobs(Skill); // Puis un buff sans effet sur les stats, pour montrer le temps restant.
	}
	// Buff : relancé, il repart pour toute sa durée (pas de cumul de la même compétence).
	ActiveBuffs.RemoveAll([&Skill](const FIkkiActiveBuff& Buff) { return Buff.SkillId == Skill.Id; });
	FIkkiActiveBuff& Buff = ActiveBuffs.AddDefaulted_GetRef();
	Buff.SkillId = Skill.Id;
	Buff.SourceId = SourceId;
	Buff.Effect = static_cast<uint8>(Skill.Effect);
	Buff.Power = Skill.GetPower();
	Buff.MissileAttack = Skill.MissileAttack;
	Buff.Precision = Skill.Precision;
	Buff.Pierce = Skill.Pierce;
	Buff.EndTime = GetNetTime() + Skill.Duration;
	if (Skill.Effect == EIkkiSkillEffect::Shield && Health)
	{
		Health->SetSkillShield(Skill.GetPower());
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
		DrainToggles(SkillRefreshInterval - RefreshTime);
		RefreshTime = SkillRefreshInterval;
		RefreshBuffs();
		ShareDome();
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
			Health->SetSkillShield(0.f);
		}
	}
	if (Removed > 0)
	{
		GetOwner()->ForceNetUpdate();
	}
}

TArray<FIkkiActiveBuff> UIkkiSkillComponent::GetRunningBuffs() const
{
	const float Now = GetNetTime();
	return ActiveBuffs.FilterByPredicate([Now](const FIkkiActiveBuff& Buff) { return Buff.EndTime > Now; });
}

TArray<FIkkiActiveBuff> UIkkiSkillComponent::GetLocalRunningBuffs(const UGameInstance& GameInstance)
{
	const APlayerController* Controller = GameInstance.GetFirstLocalPlayerController();
	const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	const UIkkiSkillComponent* Skills = Pawn ? Pawn->FindComponentByClass<UIkkiSkillComponent>() : nullptr;
	return Skills ? Skills->GetRunningBuffs() : TArray<FIkkiActiveBuff>();
}

float UIkkiSkillComponent::GetBuffBonus(EIkkiSkillEffect Effect, float Power, float Precision, EIkkiStat Stat)
{
	switch (Stat)
	{
	case EIkkiStat::Attack: return Effect == EIkkiSkillEffect::AttackBuff ? Power : 0.f;
	case EIkkiStat::Defense: return Effect == EIkkiSkillEffect::DefenseBuff || Effect == EIkkiSkillEffect::Dome ? Power : 0.f;
	case EIkkiStat::Evasion: return Effect == EIkkiSkillEffect::EvasionBuff ? Power : 0.f;
	case EIkkiStat::Precision: return Precision;
	default: return 0.f;
	}
}

FIkkiBuffStats UIkkiSkillComponent::ComputeStats() const
{
	FIkkiBuffStats Stats;
	const float Now = GetNetTime();
	// Avion et points du pilote, puis buffs en cours : tout s'additionne.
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
		Stats.MissileAttack += Buff.MissileAttack;
		Stats.Pierce += Buff.Pierce;
		const EIkkiSkillEffect Effect = static_cast<EIkkiSkillEffect>(Buff.Effect);
		Stats.Precision += GetBuffBonus(Effect, Buff.Power, Buff.Precision, EIkkiStat::Precision);
		Attack += GetBuffBonus(Effect, Buff.Power, Buff.Precision, EIkkiStat::Attack);
		Defense += GetBuffBonus(Effect, Buff.Power, Buff.Precision, EIkkiStat::Defense);
		Evasion += GetBuffBonus(Effect, Buff.Power, Buff.Precision, EIkkiStat::Evasion);
		if (Effect == EIkkiSkillEffect::FireRateBuff)
		{
			Stats.CannonIntervalFactor *= FMath::Max(SkillMinIntervalFactor, 1.f - Buff.Power / 100.f);
		}
		if (Effect == EIkkiSkillEffect::MultiMissile)
		{
			Stats.MissilesPerShot = FMath::Max(Stats.MissilesPerShot, FMath::RoundToInt(Buff.Power));
		}
	}
	// Plafonds de Data/Stats.csv, sur le total : jamais invincible ni intouchable.
	if (const UIkkiProgressionRules* Rules = GetWorld()->GetGameInstance()->GetSubsystem<UIkkiProgressionRules>())
	{
		Attack = Rules->GetStat(EIkkiStat::Attack).Limit(Attack);
		Defense = Rules->GetStat(EIkkiStat::Defense).Limit(Defense);
		Evasion = Rules->GetStat(EIkkiStat::Evasion).Limit(Evasion);
	}
	Stats.DamageFactor = 1.f + Attack / 100.f;
	Stats.DamageTakenFactor = FMath::Max(0.f, 1.f - Defense / 100.f);
	Stats.EvasionChance = FMath::Min(1.f, Evasion / 100.f);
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
