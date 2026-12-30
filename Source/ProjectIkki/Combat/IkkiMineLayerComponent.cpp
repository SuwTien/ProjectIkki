#include "Combat/IkkiMineLayerComponent.h"

#include "Combat/IkkiMine.h"
#include "Data/IkkiSkillDefinition.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Skills/IkkiSkillComponent.h"

UIkkiMineLayerComponent::UIkkiMineLayerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UIkkiMineLayerComponent::Lay(const FIkkiSkillDefinition& Skill)
{
	MulticastLay({ Skill.Id, NextSalvo++ }, GetOwner()->GetActorLocation(), GetOwner()->GetActorRotation());
}

void UIkkiMineLayerComponent::MulticastLay_Implementation(const FIkkiShotSource& Source, FVector_NetQuantize Location, FRotator Rotation)
{
	// Rang et maîtrises du poseur : connus de toutes les machines.
	APawn* Shooter = Cast<APawn>(GetOwner());
	const UIkkiSkillComponent* Skills = GetOwner()->FindComponentByClass<UIkkiSkillComponent>();
	const FIkkiSkillDefinition* Skill = Skills ? Skills->FindOwnedSkill(Source.SkillId) : nullptr;
	if (!Shooter || !Skill)
	{
		return;
	}
	const float Damage = UIkkiSkillComponent::GetBuffStats(Shooter).GetDamage(Skill->GetPower(), 0.f);
	const FVector Back = -Rotation.Vector();
	const FVector Right = FRotationMatrix(Rotation).GetUnitAxis(EAxis::Y);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(IkkiMineLay), false, Shooter);
	for (int32 Index = 0; Index < Skill->Count; ++Index)
	{
		FVector Spot = Location + Back * (Settings.FirstDistance + Index * Settings.Spacing) + Right * (Index % 2 == 0 ? Settings.SideOffset : -Settings.SideOffset);
		// En montée, l'arrière peut être sous le relief : la mine reste posée contre lui.
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByObjectType(Hit, Location, Spot, FCollisionObjectQueryParams(ECC_WorldStatic), Params))
		{
			Spot = Hit.ImpactPoint;
		}
		AIkkiMine::Spawn(*Shooter, Spot, Settings, Damage, Source);
	}
}
