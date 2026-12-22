#include "Town/IkkiInteractComponent.h"

#include "Core/IkkiNetLibrary.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Town/IkkiShopStand.h"

UIkkiInteractComponent::UIkkiInteractComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UIkkiInteractComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	AimedShop = IkkiNet::IsLocallySimulated(GetOwner()) ? FindAimedShop() : nullptr;
}

const AIkkiShopStand* UIkkiInteractComponent::FindAimedShop() const
{
	const APawn* Pawn = CastChecked<APawn>(GetOwner());
	const FVector Start = Pawn->GetActorLocation();
	const FVector Direction = FRotator(0.f, Pawn->GetControlRotation().Yaw, 0.f).Vector();
	FHitResult Hit;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(IkkiInteract), false, Pawn);
	if (!GetWorld()->LineTraceSingleByChannel(Hit, Start, Start + Direction * Range, ECC_Visibility, Params))
	{
		return nullptr;
	}
	return Cast<AIkkiShopStand>(Hit.GetActor());
}
