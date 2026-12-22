#include "Town/IkkiWalkCycleComponent.h"

#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"

UIkkiWalkCycleComponent::UIkkiWalkCycleComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UIkkiWalkCycleComponent::AddLimb(USceneComponent* Pivot, float Side)
{
	Limbs.Emplace(Pivot, Side);
}

void UIkkiWalkCycleComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const float Speed = GetOwner()->GetVelocity().Size2D();
	Phase = FMath::Fmod(Phase + UE_TWO_PI * Speed * DeltaTime / FMath::Max(1.f, StrideLength), UE_TWO_PI);
	const float Swing = FMath::Sin(Phase) * MaxSwing * FMath::Min(1.f, Speed / FMath::Max(1.f, FullSwingSpeed));
	for (const TPair<TWeakObjectPtr<USceneComponent>, float>& Limb : Limbs)
	{
		if (USceneComponent* Pivot = Limb.Key.Get())
		{
			Pivot->SetRelativeRotation(FRotator(Swing * Limb.Value, 0.f, 0.f));
		}
	}
}
