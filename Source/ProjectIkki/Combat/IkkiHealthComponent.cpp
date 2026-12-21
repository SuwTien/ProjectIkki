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
	if (IsDead() || Amount <= 0.f || !GetOwner()->HasAuthority())
	{
		return;
	}
	Health = FMath::Max(0.f, Health - Amount);
	// Envoyée tout de suite : les mobs ne sont vérifiés qu'une fois par seconde.
	GetOwner()->ForceNetUpdate();
	OnDamaged.Broadcast(DamageInstigator);
	if (IsDead())
	{
		OnDeath.Broadcast(GetOwner());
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
