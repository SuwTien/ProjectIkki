#include "Characters/IkkiLookComponent.h"

#include "Characters/IkkiCharacterRoster.h"
#include "Characters/IkkiLookCatalog.h"
#include "Core/IkkiNetLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

UIkkiLookComponent::UIkkiLookComponent()
{
	SetIsReplicatedByDefault(true);
	// Le tick attend seulement que le personnage soit piloté ici, pour annoncer son apparence une fois.
	PrimaryComponentTick.bCanEverTick = true;
}

void UIkkiLookComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UIkkiLookComponent, LookId);
}

void UIkkiLookComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!IkkiNet::IsLocallySimulated(GetOwner()))
	{
		return;
	}
	SetComponentTickEnabled(false);

	const UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	const UIkkiCharacterRoster* Roster = GameInstance ? GameInstance->GetSubsystem<UIkkiCharacterRoster>() : nullptr;
	const FIkkiCharacter* Active = Roster ? Roster->GetActive() : nullptr;
	if (!Active)
	{
		return; // Pas de personnage (essai direct dans l'éditeur) : l'apparence par défaut reste.
	}
	SetLookId(Active->LookId);
	if (!GetOwner()->HasAuthority())
	{
		ServerSetLookId(Active->LookId);
	}
}

void UIkkiLookComponent::SetLookId(FName NewLookId)
{
	if (LookId != NewLookId)
	{
		LookId = NewLookId;
		OnChanged.Broadcast();
	}
}

void UIkkiLookComponent::ServerSetLookId_Implementation(FName NewLookId)
{
	const UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	const UIkkiLookCatalog* Catalog = GameInstance ? GameInstance->GetSubsystem<UIkkiLookCatalog>() : nullptr;
	if (Catalog && Catalog->Find(NewLookId))
	{
		SetLookId(NewLookId);
	}
}

void UIkkiLookComponent::OnRep_LookId()
{
	OnChanged.Broadcast();
}
