#include "Combat/IkkiHealthComponent.h"

#include "GameFramework/Actor.h"

void UIkkiHealthComponent::BeginPlay()
{
	Super::BeginPlay();
	ResetHealth();
}

void UIkkiHealthComponent::ResetHealth()
{
	Health = MaxHealth;
}

void UIkkiHealthComponent::ApplyDamage(float Amount)
{
	if (IsDead() || Amount <= 0.f)
	{
		return;
	}
	Health = FMath::Max(0.f, Health - Amount);
	if (IsDead())
	{
		OnDeath.Broadcast(GetOwner());
	}
}
