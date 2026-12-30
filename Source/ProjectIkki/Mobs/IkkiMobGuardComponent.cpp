#include "Mobs/IkkiMobGuardComponent.h"

#include "Engine/GameInstance.h"
#include "GameFramework/Actor.h"
#include "Inventory/IkkiLoadoutComponent.h"

UIkkiMobGuardComponent::UIkkiMobGuardComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UIkkiMobGuardComponent::Setup(int32 InLevel, float InEvasion)
{
	Level = InLevel;
	Evasion = InEvasion;
}

FIkkiLevelGapEffect UIkkiMobGuardComponent::GetLevelGapEffect(const AActor& Target, const AActor* Shooter)
{
	const UIkkiMobGuardComponent* Guard = Target.FindComponentByClass<UIkkiMobGuardComponent>();
	const UIkkiLoadoutComponent* Pilot = Guard && Guard->Level > 0 && Shooter ? Shooter->FindComponentByClass<UIkkiLoadoutComponent>() : nullptr;
	const UGameInstance* GameInstance = Pilot ? Target.GetGameInstance() : nullptr;
	const UIkkiLevelGapRules* Rules = GameInstance ? GameInstance->GetSubsystem<UIkkiLevelGapRules>() : nullptr;
	return Rules ? Rules->GetEffect(Guard->Level - Pilot->GetPilotLevel()) : FIkkiLevelGapEffect();
}

float UIkkiMobGuardComponent::GetEvasion(const AActor& Target)
{
	const UIkkiMobGuardComponent* Guard = Target.FindComponentByClass<UIkkiMobGuardComponent>();
	return Guard ? Guard->Evasion : 0.f;
}
