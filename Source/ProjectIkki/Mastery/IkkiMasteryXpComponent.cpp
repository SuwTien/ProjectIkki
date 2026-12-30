#include "Mastery/IkkiMasteryXpComponent.h"

#include "Combat/IkkiBlast.h"
#include "Combat/IkkiCombatStateComponent.h"
#include "Combat/IkkiHealthComponent.h"
#include "Combat/IkkiShotSource.h"
#include "Combat/IkkiTargetableComponent.h"
#include "Core/IkkiLevelText.h"
#include "Core/IkkiNetLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Flight/IkkiBoostComponent.h"
#include "Flight/IkkiFlightComponent.h"
#include "Inventory/IkkiLoadoutComponent.h"
#include "Mastery/IkkiMasteries.h"
#include "Mastery/IkkiMasteryCatalog.h"
#include "Skills/IkkiSkillComponent.h"

namespace
{
	/** Le boost et la marche arrière sont regardés quelques fois par seconde. */
	constexpr float MasteryTickInterval = 0.25f;
	constexpr float MasteryFlushInterval = 1.f;
	/** Écriture sur le disque de temps en temps, en s ; et toujours à un niveau gagné ou en quittant la map. */
	constexpr float MasterySaveInterval = 30.f;
	constexpr double MasteryMessageDuration = 5.0;
	/** Bien plus que les salves en vol au même moment, bien moins que les 256 numéros. */
	constexpr int32 MasterySalvosKept = 16;
}

UIkkiMasteryXpComponent::UIkkiMasteryXpComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = MasteryTickInterval;
	SetIsReplicatedByDefault(true);
}

void UIkkiMasteryXpComponent::BeginPlay()
{
	Super::BeginPlay();
	UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>();
	if (Health && GetOwner()->HasAuthority())
	{
		Health->OnSkillShieldAbsorbed.AddUObject(this, &UIkkiMasteryXpComponent::HandleShieldAbsorbed);
	}
}

void UIkkiMasteryXpComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UIkkiMasteries* Masteries = GetMasteries();
	if (LevelGainedHandle.IsValid() && Masteries) // Chez le pilote seulement.
	{
		Masteries->OnLevelGained.Remove(LevelGainedHandle);
		LevelGainedHandle.Reset();
		GiveToPilot(Pending);
		Masteries->SaveIfChanged();
	}
	Super::EndPlay(EndPlayReason);
}

void UIkkiMasteryXpComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const bool bPilot = IkkiNet::IsLocallySimulated(GetOwner());
	if (bPilot)
	{
		if (!LevelGainedHandle.IsValid())
		{
			LevelGainedHandle = GetMasteries()->OnLevelGained.AddUObject(this, &UIkkiMasteryXpComponent::HandleLevelGained);
			TimeToSave = MasterySaveInterval;
		}
		CountFlight(DeltaTime);
		TimeToSave -= DeltaTime;
		if (TimeToSave <= 0.f)
		{
			TimeToSave = MasterySaveInterval;
			GetMasteries()->SaveIfChanged();
		}
	}
	TimeToFlush -= DeltaTime;
	if (TimeToFlush <= 0.f)
	{
		TimeToFlush = MasteryFlushInterval;
		Flush();
	}
}

void UIkkiMasteryXpComponent::CountFlight(float DeltaTime)
{
	const UIkkiBoostComponent* Boost = GetOwner()->FindComponentByClass<UIkkiBoostComponent>();
	if (Boost && Boost->IsBoosting())
	{
		Add(GetCatalog().FindForSource(EIkkiMasterySource::Boost), DeltaTime);
	}
	const UIkkiFlightComponent* Flight = GetOwner()->FindComponentByClass<UIkkiFlightComponent>();
	if (Flight && Flight->WantsReverse())
	{
		Add(GetCatalog().FindForSource(EIkkiMasterySource::Reverse), DeltaTime);
	}
}

void UIkkiMasteryXpComponent::Flush()
{
	const bool bPilot = IkkiNet::IsLocallySimulated(GetOwner());
	if (!Pending.IsEmpty())
	{
		const TArray<FIkkiMasteryGain> Gains = MoveTemp(Pending);
		Pending.Reset();
		if (bPilot)
		{
			GiveToPilot(Gains);
		}
		else if (GetOwner()->HasAuthority())
		{
			ClientReceiveXp(Gains);
		}
	}
	UIkkiLoadoutComponent* Loadout = bPilot && bLevelsToSend ? GetOwner()->FindComponentByClass<UIkkiLoadoutComponent>() : nullptr;
	if (Loadout)
	{
		bLevelsToSend = false;
		Loadout->SendLocalLoadout();
	}
}

void UIkkiMasteryXpComponent::ClientReceiveXp_Implementation(const TArray<FIkkiMasteryGain>& Gains)
{
	GiveToPilot(Gains);
}

void UIkkiMasteryXpComponent::GiveToPilot(const TArray<FIkkiMasteryGain>& Gains)
{
	if (UIkkiMasteries* Masteries = GetMasteries())
	{
		for (const FIkkiMasteryGain& Gain : Gains)
		{
			Masteries->AddXp(Gain.Id, Gain.Xp);
		}
	}
}

void UIkkiMasteryXpComponent::HandleLevelGained(FName Id, int32 NewLevel)
{
	bLevelsToSend = true;
	if (const FIkkiMasteryDefinition* Mastery = GetCatalog().Find(Id))
	{
		Message = FString::Printf(TEXT("%s %s"), *Mastery->Name, *IkkiLevelText::Make(NewLevel));
		MessageTime = GetWorld()->GetTimeSeconds();
	}
}

FString UIkkiMasteryXpComponent::GetRecentMessage() const
{
	return GetWorld()->GetTimeSeconds() - MessageTime < MasteryMessageDuration ? Message : FString();
}

const UIkkiMasteryCatalog& UIkkiMasteryXpComponent::GetCatalog() const
{
	return *GetWorld()->GetGameInstance()->GetSubsystem<UIkkiMasteryCatalog>();
}

UIkkiMasteries* UIkkiMasteryXpComponent::GetMasteries() const
{
	const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UIkkiMasteries>() : nullptr;
}

void UIkkiMasteryXpComponent::Add(const FIkkiMasteryDefinition* Mastery, float Units)
{
	if (!Mastery || Units <= 0.f || Mastery->Xp <= 0.f)
	{
		return;
	}
	const UIkkiCombatStateComponent* Combat = GetOwner()->FindComponentByClass<UIkkiCombatStateComponent>();
	if (Mastery->bCombatOnly && Combat && !Combat->IsInCombat())
	{
		return;
	}
	FIkkiMasteryGain* Gain = Pending.FindByPredicate([Mastery](const FIkkiMasteryGain& Other) { return Other.Id == Mastery->Id; });
	if (!Gain)
	{
		Gain = &Pending.AddDefaulted_GetRef();
		Gain->Id = Mastery->Id;
	}
	Gain->Xp += Units * Mastery->Xp;
}

void UIkkiMasteryXpComponent::AddForSkill(FName SkillId, EIkkiMasterySource Source, float Units)
{
	const FIkkiMasteryDefinition* Mastery = GetCatalog().FindForSkill(SkillId);
	Add(Mastery && Mastery->Source == Source ? Mastery : nullptr, Units);
}

const FIkkiMasteryDefinition* UIkkiMasteryXpComponent::FindWeaponMastery(EIkkiItemType WeaponType) const
{
	const UIkkiLoadoutComponent* Loadout = GetOwner()->FindComponentByClass<UIkkiLoadoutComponent>();
	const FIkkiItemDefinition* Weapon = Loadout ? Loadout->FindEquipped(WeaponType) : nullptr;
	return Weapon ? GetCatalog().FindForWeapon(*Weapon) : nullptr;
}

UIkkiMasteryXpComponent* UIkkiMasteryXpComponent::FindForHit(const AActor* Shooter, const AActor& Victim)
{
	const UIkkiTargetableComponent* Target = Victim.FindComponentByClass<UIkkiTargetableComponent>();
	const UIkkiHealthComponent* Health = Victim.FindComponentByClass<UIkkiHealthComponent>();
	if (!Shooter || !Victim.HasAuthority() || !Target || !Health || Health->IsDead() || !IkkiBlast::IsEnemy(Shooter, *Target))
	{
		return nullptr;
	}
	UIkkiCombatStateComponent::Notify(Shooter); // Celui qui est touché l'apprend par ses dégâts.
	return Shooter->FindComponentByClass<UIkkiMasteryXpComponent>();
}

void UIkkiMasteryXpComponent::ReportCannonHit(const AActor* Shooter, const AActor& Victim)
{
	UIkkiMasteryXpComponent* Receiver = FindForHit(Shooter, Victim);
	if (!Receiver)
	{
		return;
	}
	Receiver->Add(Receiver->FindWeaponMastery(EIkkiItemType::Cannon), 1.f);
	const UIkkiSkillComponent* Skills = Shooter->FindComponentByClass<UIkkiSkillComponent>();
	if (const FIkkiSkillDefinition* Turret = Skills ? Skills->FindActiveTurret() : nullptr)
	{
		Receiver->AddForSkill(Turret->Id, EIkkiMasterySource::TurretHit, 1.f);
	}
}

void UIkkiMasteryXpComponent::ReportMissileHit(const AActor* Shooter, const AActor& Victim, const FIkkiShotSource& Shot)
{
	UIkkiMasteryXpComponent* Receiver = FindForHit(Shooter, Victim);
	if (!Receiver)
	{
		return;
	}
	if (Shot.SkillId.IsNone())
	{
		Receiver->Add(Receiver->FindWeaponMastery(EIkkiItemType::Missile), 1.f);
		return;
	}
	// Une salve compte une fois, quel que soit le nombre de bombes et d'ennemis.
	if (!Receiver->CountedSalvos.Contains(Shot.Salvo))
	{
		Receiver->CountedSalvos.Add(Shot.Salvo);
		if (Receiver->CountedSalvos.Num() > MasterySalvosKept)
		{
			Receiver->CountedSalvos.RemoveAt(0);
		}
		Receiver->AddForSkill(Shot.SkillId, EIkkiMasterySource::BombingHit, 1.f);
	}
}

void UIkkiMasteryXpComponent::ReportSkillUse(const FIkkiSkillDefinition& Skill)
{
	AddForSkill(Skill.Id, EIkkiMasterySource::SkillUse, 1.f);
	const UIkkiSkillComponent* Skills = GetOwner()->FindComponentByClass<UIkkiSkillComponent>();
	for (const FName& PartId : Skill.GroupParts)
	{
		if (Skills && Skills->FindOwnedSkill(PartId))
		{
			AddForSkill(PartId, EIkkiMasterySource::SkillUse, 1.f);
		}
	}
}

void UIkkiMasteryXpComponent::ReportHeal(FName SkillId, float Points)
{
	AddForSkill(SkillId, EIkkiMasterySource::Heal, Points);
}

void UIkkiMasteryXpComponent::ReportDodge()
{
	Add(GetCatalog().FindForSource(EIkkiMasterySource::Dodge), 1.f);
}

void UIkkiMasteryXpComponent::HandleShieldAbsorbed(float Points)
{
	Add(GetCatalog().FindForSource(EIkkiMasterySource::ShieldAbsorb), Points);
}
