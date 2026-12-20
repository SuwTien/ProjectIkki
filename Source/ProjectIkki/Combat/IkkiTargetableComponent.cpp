#include "Combat/IkkiTargetableComponent.h"

#include "GameFramework/Actor.h"
#include "UObject/UObjectIterator.h"

void UIkkiTargetableComponent::GetAllTargets(const UWorld* World, TArray<UIkkiTargetableComponent*>& OutTargets)
{
	OutTargets.Reset();
	for (TObjectIterator<UIkkiTargetableComponent> It; It; ++It)
	{
		if (It->GetWorld() == World && IsValid(It->GetOwner()) && It->IsRegistered())
		{
			OutTargets.Add(*It);
		}
	}
}
