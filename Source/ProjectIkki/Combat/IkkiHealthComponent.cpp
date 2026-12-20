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

void UIkkiHealthComponent::ApplyDamage(float Amount)
{
	if (IsDead() || Amount <= 0.f || !GetOwner()->HasAuthority())
	{
		return;
	}
	Health = FMath::Max(0.f, Health - Amount);
	if (IsDead())
	{
		OnDeath.Broadcast(GetOwner());
	}
}
