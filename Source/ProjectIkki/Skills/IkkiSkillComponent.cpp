#include "Skills/IkkiSkillComponent.h"

#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiTurretComponent.h"
#include "Core/IkkiPlayerState.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Flight/IkkiManeuverComponent.h"
#include "Formation/IkkiFormations.h"
#include "GameFramework/Controller.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "Inventory/IkkiLoadoutComponent.h"
#include "Net/UnrealNetwork.h"
#include "Network/IkkiWarpComponent.h"
#include "Progression/IkkiProgressionRules.h"
#include "Skills/IkkiFluxComponent.h"
#include "Skills/IkkiSkillBar.h"
#include "Skills/IkkiSkillCatalog.h"

namespace
{
	/** Le serveur range les buffs finis quelques fois par seconde. */
	constexpr float SkillRefreshInterval = 0.2f;
	/** Portée sur un joueur hors de sa formation, en cm. */
	constexpr float SkillPlayerTargetRange = 200000.f;
	constexpr float SkillTargetMessageDuration = 3.f;

	/** Serveur : dit au joueur visé qui lui lance quoi. */
	void TellTarget(const AActor& Caster, const AActor& Target, const FIkkiSkillDefinition& Skill)
	{
		const APawn* CasterPawn = Cast<APawn>(&Caster);
		const APawn* TargetPawn = Cast<APawn>(&Target);
		const AController* Controller = TargetPawn ? TargetPawn->GetController() : nullptr;
		UIkkiWarpComponent* Messages = Controller ? Controller->FindComponentByClass<UIkkiWarpComponent>() : nullptr;
		if (Messages && CasterPawn && CasterPawn->GetPlayerState())
		{
			Messages->ClientShowMessage(FString::Printf(TEXT("%s vous lance %s."), *CasterPawn->GetPlayerState()->GetPlayerName(), *Skill.Name), SkillTargetMessageDuration);
		}
	}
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
	const UIkkiSkillCatalog* Catalog = GetWorld()->GetGameInstance()->GetSubsystem<UIkkiSkillCatalog>();
	const UIkkiLoadoutComponent* Loadout = GetOwner()->FindComponentByClass<UIkkiLoadoutComponent>();
	const int32 Rank = Loadout ? Loadout->GetSkillRank(SkillId) : 0;
	const FIkkiSkillDefinition* Skill = Catalog && Rank > 0 ? Catalog->FindRank(SkillId, Rank) : nullptr;
	return Skill && Skill->FitsClass(Loadout->GetAircraftClasses()) ? Skill : nullptr;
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
	const FIkkiSkillDefinition* Skill = !SkillId.IsNone() && GetCooldownLeft(SkillId, Unused) <= 0.f ? FindOwnedSkill(SkillId) : nullptr;
	if (Skill && Skill->IsToggle())
	{
		return CanToggle(*Skill) ? Skill : nullptr;
	}
	const UIkkiFluxComponent* FluxGauge = GetOwner()->FindComponentByClass<UIkkiFluxComponent>();
	return Skill && (!FluxGauge || FluxGauge->GetFlux() >= Skill->FluxCost) ? Skill : nullptr;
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

void UIkkiSkillComponent::UseSkill(FName SkillId, AActor* Target)
{
	// Une manœuvre se fait ici, chez le pilote, sans attendre la réponse du serveur : elle sert à esquiver.
	const FIkkiSkillDefinition* Skill = FindOwnedSkill(SkillId);
	UIkkiManeuverComponent* Maneuver = Skill && Skill->IsManeuver() ? GetOwner()->FindComponentByClass<UIkkiManeuverComponent>() : nullptr;
	const UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>();
	if (Maneuver && (!Maneuver->CanStart() || UIkkiTurretComponent::IsTurretOn(GetOwner()) || (Health && Health->IsDead())))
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
	if (!Skill || (Health && Health->IsDead()) || GetCooldownLeft(SkillId, Unused) > 0.f)
	{
		return false;
	}
	if (Skill->IsToggle())
	{
		return Toggle(*Skill);
	}
	// Cible partie, abattue ou trop loin entre-temps : rien n'est dépensé.
	if (!Target || !CanTarget(*GetOwner(), *Target, Skill->Target))
	{
		return false;
	}
	// Chaque lancement coûte du Flux.
	UIkkiFluxComponent* FluxGauge = GetOwner()->FindComponentByClass<UIkkiFluxComponent>();
	if (FluxGauge && !FluxGauge->TryConsume(Skill->FluxCost))
	{
		return false;
	}
	Target->FindComponentByClass<UIkkiSkillComponent>()->Apply(*Skill, Skill->Id, *GetOwner());
	if (Target != GetOwner())
	{
		TellTarget(*GetOwner(), *Target, *Skill);
		Target->ForceNetUpdate();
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
		const UIkkiSkillCatalog* Catalog = GetWorld()->GetGameInstance()->GetSubsystem<UIkkiSkillCatalog>();
		const UIkkiLoadoutComponent* Loadout = Caster.FindComponentByClass<UIkkiLoadoutComponent>();
		for (const FName& PartId : Skill.GroupParts)
		{
			const int32 PartRank = Loadout ? Loadout->GetSkillRank(PartId) : 0;
			const FIkkiSkillDefinition* Part = Catalog && !bFromGroup && PartRank > 0 ? Catalog->FindRank(PartId, PartRank) : nullptr;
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
	if (Skill.Effect == EIkkiSkillEffect::Repair)
	{
		if (Health)
		{
			// Bonus de soin de l'avion qui lance.
			const UIkkiLoadoutComponent* Healer = Caster.FindComponentByClass<UIkkiLoadoutComponent>();
			Health->Heal(Skill.Power * (1.f + (Healer ? Healer->GetShipSheet().Healing : 0.f) / 100.f));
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
		Health->SetSkillShield(Skill.Power);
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
		switch (static_cast<EIkkiSkillEffect>(Buff.Effect))
		{
		case EIkkiSkillEffect::AttackBuff: Attack += Buff.Power; break;
		case EIkkiSkillEffect::DefenseBuff: Defense += Buff.Power; break;
		case EIkkiSkillEffect::EvasionBuff: Evasion += Buff.Power; break;
		case EIkkiSkillEffect::MultiMissile: Stats.MissilesPerShot = FMath::Max(Stats.MissilesPerShot, FMath::RoundToInt(Buff.Power)); break;
		default: break;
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
