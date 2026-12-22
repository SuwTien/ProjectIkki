#include "Skills/IkkiSkillBar.h"

#include "Characters/IkkiCharacterRoster.h"
#include "Engine/GameInstance.h"
#include "Skills/IkkiSkillCatalog.h"

void UIkkiSkillBar::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UIkkiSkillCatalog>();
	Collection.InitializeDependency<UIkkiCharacterRoster>();
	Load();
	GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->OnCharacterChanged.AddUObject(this, &UIkkiSkillBar::Reload);
}

void UIkkiSkillBar::Load()
{
	Saved = GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->LoadOrCreateSave<UIkkiSkillBarSave>(IkkiCharacterSaves::SkillBar);
}

void UIkkiSkillBar::Reload()
{
	Load();
	OnChanged.Broadcast();
}

TArray<FName>& UIkkiSkillBar::GetBar(TCHAR Class)
{
	const FString Key = FString::Chr(Class);
	FIkkiSkillBarSlots* Bar = Saved->Bars.Find(Key);
	if (!Bar)
	{
		// Première fois avec cette classe : une barre vide (on y glisse ce qu'on achète).
		Bar = &Saved->Bars.Add(Key);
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
	GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->StoreSave(Saved, IkkiCharacterSaves::SkillBar);
}

void UIkkiSkillBar::RemoveUnusable(TCHAR Class, TArray<FName>& Slots)
{
	// Barre gardée avec des compétences retirées du tableau ou devenues briques internes (classe « - ») : on les enlève.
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
	if (bRemoved)
	{
		Save();
	}
}
