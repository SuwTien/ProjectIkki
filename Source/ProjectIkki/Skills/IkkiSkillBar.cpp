#include "Skills/IkkiSkillBar.h"

#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Skills/IkkiSkillCatalog.h"

namespace
{
	const FString SkillBarSlotName = TEXT("IkkiSkillBar");
}

void UIkkiSkillBar::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UIkkiSkillCatalog>();
	Saved = Cast<UIkkiSkillBarSave>(UGameplayStatics::LoadGameFromSlot(SkillBarSlotName, 0));
	if (!Saved)
	{
		Saved = Cast<UIkkiSkillBarSave>(UGameplayStatics::CreateSaveGameObject(UIkkiSkillBarSave::StaticClass()));
	}
}

TArray<FName>& UIkkiSkillBar::GetBar(TCHAR Class)
{
	const FString Key = FString::Chr(Class);
	FIkkiSkillBarSlots* Bar = Saved->Bars.Find(Key);
	if (!Bar)
	{
		// Première fois avec cette classe : ses compétences dans l'ordre du tableau.
		Bar = &Saved->Bars.Add(Key);
		if (const UIkkiSkillCatalog* Catalog = GetGameInstance()->GetSubsystem<UIkkiSkillCatalog>())
		{
			TArray<const FIkkiSkillDefinition*> Skills;
			Catalog->GetForClass(Class, Skills);
			for (const FIkkiSkillDefinition* Skill : Skills)
			{
				Bar->Slots.Add(Skill->Id);
			}
		}
	}
	Bar->Slots.SetNum(SlotCount);
	RemoveUnusable(Class, Bar->Slots);
	return Bar->Slots;
}

FName UIkkiSkillBar::GetSlot(TCHAR Class, int32 Index)
{
	return Index >= 0 && Index < SlotCount ? GetBar(Class)[Index] : NAME_None;
}

void UIkkiSkillBar::SetSlot(TCHAR Class, int32 Index, FName SkillId)
{
	if (Index < 0 || Index >= SlotCount)
	{
		return;
	}
	TArray<FName>& Bar = GetBar(Class);
	// Une compétence n'est qu'une fois sur la barre : son ancienne case se vide.
	if (!SkillId.IsNone())
	{
		for (FName& Other : Bar)
		{
			if (Other == SkillId)
			{
				Other = NAME_None;
			}
		}
	}
	Bar[Index] = SkillId;
	Save();
	OnChanged.Broadcast();
}

void UIkkiSkillBar::SwapSlots(TCHAR Class, int32 IndexA, int32 IndexB)
{
	if (IndexA < 0 || IndexA >= SlotCount || IndexB < 0 || IndexB >= SlotCount)
	{
		return;
	}
	TArray<FName>& Bar = GetBar(Class);
	Bar.Swap(IndexA, IndexB);
	Save();
	OnChanged.Broadcast();
}

void UIkkiSkillBar::Save() const
{
	UGameplayStatics::SaveGameToSlot(Saved, SkillBarSlotName, 0);
}

void UIkkiSkillBar::RemoveUnusable(TCHAR Class, TArray<FName>& Slots)
{
	// Barre gardée avec des compétences retirées du tableau ou devenues briques internes (classe « - ») :
	// on les enlève et on met à leur place les compétences de la classe absentes de la barre (le groupe de buffs...).
	const UIkkiSkillCatalog* Catalog = GetGameInstance()->GetSubsystem<UIkkiSkillCatalog>();
	if (!Catalog)
	{
		return;
	}
	bool bRemoved = false;
	for (FName& Id : Slots)
	{
		const FIkkiSkillDefinition* Skill = Id.IsNone() ? nullptr : Catalog->Find(Id);
		if (!Id.IsNone() && (!Skill || !Skill->FitsClass(Class)))
		{
			Id = NAME_None;
			bRemoved = true;
		}
	}
	if (!bRemoved)
	{
		return;
	}
	TArray<const FIkkiSkillDefinition*> Skills;
	Catalog->GetForClass(Class, Skills);
	for (const FIkkiSkillDefinition* Skill : Skills)
	{
		int32 EmptyIndex = INDEX_NONE;
		if (!Slots.Contains(Skill->Id) && Slots.Find(NAME_None, EmptyIndex))
		{
			Slots[EmptyIndex] = Skill->Id;
		}
	}
	Save();
}
