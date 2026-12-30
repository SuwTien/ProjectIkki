#include "Combat/IkkiCombatStateComponent.h"

#include "Combat/IkkiHealthComponent.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

UIkkiCombatStateComponent::UIkkiCombatStateComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.5f;
	SetIsReplicatedByDefault(true);
}

void UIkkiCombatStateComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UIkkiCombatStateComponent, bInCombat, COND_OwnerOnly);
}

void UIkkiCombatStateComponent::BeginPlay()
{
	Super::BeginPlay();
	UIkkiHealthComponent* Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>();
	if (Health && GetOwner()->HasAuthority())
	{
		Health->OnDamaged.AddUObject(this, &UIkkiCombatStateComponent::HandleDamaged);
	}
}

void UIkkiCombatStateComponent::HandleDamaged(AActor* DamageInstigator)
{
	if (DamageInstigator && DamageInstigator != GetOwner()) // Un choc contre le décor n'est pas un combat.
	{
		Notify(GetOwner());
	}
}

void UIkkiCombatStateComponent::Notify(const AActor* Actor)
{
	UIkkiCombatStateComponent* State = Actor && Actor->HasAuthority() ? Actor->FindComponentByClass<UIkkiCombatStateComponent>() : nullptr;
	if (State)
	{
		State->TimeLeft = State->CombatDuration;
		State->bInCombat = true;
	}
}

void UIkkiCombatStateComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (GetOwner()->HasAuthority() && bInCombat)
	{
		TimeLeft -= DeltaTime;
		bInCombat = TimeLeft > 0.f;
	}
}
