#include "Combat/IkkiHealthComponent.h"

#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

UIkkiHealthComponent::UIkkiHealthComponent()
{
	SetIsReplicatedByDefault(true);
}

void UIkkiHealthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UIkkiHealthComponent, Health);
	DOREPLIFETIME(UIkkiHealthComponent, Shield);
}

void UIkkiHealthComponent::BeginPlay()
{
	Super::BeginPlay();
	ResetHealth();
}

void UIkkiHealthComponent::ResetHealth()
{
	Health = MaxHealth;
}

void UIkkiHealthComponent::ApplyDamage(float Amount, AActor* DamageInstigator)
{
	ApplyRawDamage(Amount * DamageTakenFactor, DamageInstigator);
}

void UIkkiHealthComponent::ApplyRawDamage(float Amount, AActor* DamageInstigator)
{
	if (IsDead() || Amount <= 0.f || !GetOwner()->HasAuthority())
	{
		return;
	}
	// Le bouclier d'abord, puis la vie.
	const float Absorbed = FMath::Min(Shield, Amount);
	Shield -= Absorbed;
	Health = FMath::Max(0.f, Health - (Amount - Absorbed));
	// Envoyée tout de suite : les mobs ne sont vérifiés qu'une fois par seconde.
	GetOwner()->ForceNetUpdate();
	OnDamaged.Broadcast(DamageInstigator);
	if (IsDead())
	{
		OnDeath.Broadcast(GetOwner());
	}
}

void UIkkiHealthComponent::Heal(float Amount)
{
	if (IsDead() || Amount <= 0.f || !GetOwner()->HasAuthority())
	{
		return;
	}
	Health = FMath::Min(MaxHealth, Health + Amount);
	GetOwner()->ForceNetUpdate();
}

void UIkkiHealthComponent::SetShield(float Points)
{
	if (GetOwner()->HasAuthority())
	{
		Shield = FMath::Max(0.f, Points);
	}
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
