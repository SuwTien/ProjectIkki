#include "Characters/IkkiCharacterRoster.h"

namespace
{
	const TCHAR* const RosterSlotName = TEXT("IkkiCharacters");
}

void UIkkiCharacterRoster::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Saved = Cast<UIkkiRosterSave>(UGameplayStatics::LoadGameFromSlot(RosterSlotName, 0));
	if (!Saved)
	{
		Saved = Cast<UIkkiRosterSave>(UGameplayStatics::CreateSaveGameObject(UIkkiRosterSave::StaticClass()));
	}
}

const FIkkiCharacter* UIkkiCharacterRoster::GetActive() const
{
	return Saved->Characters.FindByPredicate([this](const FIkkiCharacter& Character) { return Character.Id == Saved->ActiveId; });
}

FText UIkkiCharacterRoster::GetNameError(const FString& Name) const
{
	const FString Trimmed = Name.TrimStartAndEnd();
	if (Trimmed.IsEmpty())
	{
		return FText::FromString(TEXT("\u00C9cris un nom."));
	}
	if (Trimmed.Len() > MaxNameLength)
	{
		return FText::FromString(FString::Printf(TEXT("%d lettres au maximum."), MaxNameLength));
	}
	const bool bTaken = Saved->Characters.ContainsByPredicate(
		[&Trimmed](const FIkkiCharacter& Character) { return Character.Name.Equals(Trimmed, ESearchCase::IgnoreCase); });
	return bTaken ? FText::FromString(TEXT("Tu as d\u00E9j\u00E0 un personnage de ce nom.")) : FText::GetEmpty();
}

bool UIkkiCharacterRoster::Create(const FString& Name, FName LookId)
{
	if (IsFull() || !GetNameError(Name).IsEmpty())
	{
		return false;
	}
	FIkkiCharacter& Character = Saved->Characters.AddDefaulted_GetRef();
	Character.Id = Saved->NextId++;
	Character.Name = Name.TrimStartAndEnd();
	Character.LookId = LookId;
	Saved->ActiveId = Character.Id;
	SaveRoster();
	OnCharacterChanged.Broadcast();
	return true;
}

void UIkkiCharacterRoster::Select(int32 Id)
{
	const bool bExists = Saved->Characters.ContainsByPredicate([Id](const FIkkiCharacter& Character) { return Character.Id == Id; });
	if (!bExists || Id == Saved->ActiveId)
	{
		return;
	}
	Saved->ActiveId = Id;
	SaveRoster();
	OnCharacterChanged.Broadcast();
}

void UIkkiCharacterRoster::ResetActive()
{
	if (GetActive())
	{
		DeleteActiveSaves();
		OnCharacterChanged.Broadcast();
	}
}

void UIkkiCharacterRoster::EraseActive()
{
	if (!GetActive())
	{
		return;
	}
	DeleteActiveSaves();
	Saved->Characters.RemoveAll([this](const FIkkiCharacter& Character) { return Character.Id == Saved->ActiveId; });
	Saved->ActiveId = Saved->Characters.IsEmpty() ? INDEX_NONE : Saved->Characters[0].Id;
	SaveRoster();
	OnCharacterChanged.Broadcast();
}

void UIkkiCharacterRoster::StoreSave(USaveGame* Save, const TCHAR* BaseName) const
{
	UGameplayStatics::SaveGameToSlot(Save, GetSlotFor(BaseName), 0);
}

FString UIkkiCharacterRoster::GetSlotFor(const TCHAR* BaseName) const
{
	// Sans personnage (tout premier lancement) : les fichiers d'avant, que le personnage 0 reprendra.
	const FIkkiCharacter* Active = GetActive();
	return Active && Active->Id > 0 ? FString::Printf(TEXT("%s_%d"), BaseName, Active->Id) : FString(BaseName);
}

void UIkkiCharacterRoster::DeleteActiveSaves() const
{
	for (const TCHAR* BaseName : IkkiCharacterSaves::All)
	{
		UGameplayStatics::DeleteGameInSlot(GetSlotFor(BaseName), 0);
	}
}

void UIkkiCharacterRoster::SaveRoster() const
{
	UGameplayStatics::SaveGameToSlot(Saved, RosterSlotName, 0);
}
