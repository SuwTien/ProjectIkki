#include "Combat/IkkiHealthComponent.h"

#include "GameFramework/Actor.h"
#include "Mobs/IkkiMobGuardComponent.h"
#include "Net/UnrealNetwork.h"
#include "Skills/IkkiSkillComponent.h"

UIkkiHealthComponent::UIkkiHealthComponent()
{
	SetIsReplicatedByDefault(true);
}

void UIkkiHealthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UIkkiHealthComponent, Health);
	DOREPLIFETIME(UIkkiHealthComponent, SkillShield);
	DOREPLIFETIME(UIkkiHealthComponent, HullShield);
}

void UIkkiHealthComponent::BeginPlay()
{
	Super::BeginPlay();
	// Chez les autres, les vraies valeurs sont déjà arrivées du serveur.
	if (GetOwner()->HasAuthority())
	{
		ResetHealth();
	}
}

void UIkkiHealthComponent::ResetHealth()
{
	Health = MaxHealth;
	HullShield = MaxHullShield;
}

void UIkkiHealthComponent::ApplyDamage(float Amount, AActor* DamageInstigator)
{
	// La pénétration se retire de la défense : sans défense, elle ne change rien.
	const float Pierce = UIkkiSkillComponent::GetBuffStats(DamageInstigator).Pierce / 100.f;
	const float DefenseFactor = FMath::Min(FMath::Max(1.f, DamageTakenFactor), DamageTakenFactor + Pierce);
	const float GapFactor = 1.f - UIkkiMobGuardComponent::GetLevelGapEffect(*GetOwner(), DamageInstigator).DamageCut / 100.f;
	ApplyRawDamage(Amount * DefenseFactor * GapFactor, DamageInstigator);
}

void UIkkiHealthComponent::ApplyRawDamage(float Amount, AActor* DamageInstigator)
{
	if (IsDead() || Amount <= 0.f || !GetOwner()->HasAuthority())
	{
		return;
	}
	// Le bouclier de la compétence d'abord, puis celui de l'avion, puis la vie.
	const float SkillAbsorbed = FMath::Min(SkillShield, Amount);
	SkillShield -= SkillAbsorbed;
	if (SkillAbsorbed > 0.f)
	{
		OnSkillShieldAbsorbed.Broadcast(SkillAbsorbed);
	}
	const float HullAbsorbed = FMath::Min(HullShield, Amount - SkillAbsorbed);
	HullShield -= HullAbsorbed;
	Health = FMath::Max(0.f, Health - (Amount - SkillAbsorbed - HullAbsorbed));
	// Envoyée tout de suite : les mobs ne sont vérifiés qu'une fois par seconde.
	GetOwner()->ForceNetUpdate();
	OnDamaged.Broadcast(DamageInstigator);
	if (IsDead())
	{
		OnDeath.Broadcast(GetOwner());
	}
}

float UIkkiHealthComponent::Heal(float Amount)
{
	if (IsDead() || Amount <= 0.f || !GetOwner()->HasAuthority())
	{
		return 0.f;
	}
	const float Before = Health;
	Health = FMath::Min(MaxHealth, Health + Amount);
	GetOwner()->ForceNetUpdate();
	return Health - Before;
}

float UIkkiHealthComponent::HealHullShield(float Amount)
{
	if (IsDead() || Amount <= 0.f || !GetOwner()->HasAuthority())
	{
		return 0.f;
	}
	const float Before = HullShield;
	HullShield = FMath::Min(MaxHullShield, HullShield + Amount);
	GetOwner()->ForceNetUpdate();
	return HullShield - Before;
}

void UIkkiHealthComponent::Regenerate(float HealthPoints, float HullShieldPoints)
{
	if (IsDead() || !GetOwner()->HasAuthority())
	{
		return;
	}
	Health = FMath::Min(MaxHealth, Health + HealthPoints);
	HullShield = FMath::Min(MaxHullShield, HullShield + HullShieldPoints);
}

void UIkkiHealthComponent::SetSkillShield(float Points)
{
	if (GetOwner()->HasAuthority())
	{
		SkillShield = FMath::Max(0.f, Points);
	}
}

void UIkkiHealthComponent::SetMaxHullShield(float NewMax)
{
	const float Ratio = GetHullShieldRatio();
	MaxHullShield = FMath::Max(0.f, NewMax);
	if (GetOwner()->HasAuthority())
	{
		HullShield = Ratio * MaxHullShield;
	}
}

void UIkkiHealthComponent::RestoreRatios(float HealthRatio, float HullShieldRatio)
{
	if (IsDead() || !GetOwner()->HasAuthority())
	{
		return;
	}
	Health = FMath::Max(1.f, FMath::Clamp(HealthRatio, 0.f, 1.f) * MaxHealth);
	HullShield = FMath::Clamp(HullShieldRatio, 0.f, 1.f) * MaxHullShield;
	GetOwner()->ForceNetUpdate();
}

void UIkkiHealthComponent::SetMaxHealth(float NewMax)
{
	const float Ratio = GetHealthRatio();
	MaxHealth = FMath::Max(1.f, NewMax);
	// Avant BeginPlay (vie à 0) ou mort : rien à ajuster, la réapparition remettra le plein.
	if (GetOwner()->HasAuthority() && !IsDead())
	{
		Health = FMath::Max(1.f, Ratio * MaxHealth);
	}
}
