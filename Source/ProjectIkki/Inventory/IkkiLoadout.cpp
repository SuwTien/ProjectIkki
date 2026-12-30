#include "Inventory/IkkiLoadout.h"

#include "Data/IkkiItemDefinition.h"
#include "Data/IkkiStatDefinition.h"
#include "Engine/GameInstance.h"
#include "Inventory/IkkiItemBonusMath.h"
#include "Inventory/IkkiItemCatalog.h"
#include "Mastery/IkkiMasteries.h"
#include "Mastery/IkkiMasteryCatalog.h"
#include "Progression/IkkiProgression.h"
#include "Progression/IkkiProgressionRules.h"
#include "Skills/IkkiSkillCatalog.h"
#include "Skills/IkkiSkillOwnership.h"

FName FIkkiLoadout::GetShipId() const
{
	constexpr int32 ShipIndex = static_cast<int32>(EIkkiItemType::Ship);
	return Equipped.IsValidIndex(ShipIndex) ? Equipped[ShipIndex].Id : FName();
}

int32 FIkkiLoadout::GetMasteryLevel(FName MasteryId) const
{
	const FIkkiMasteryLevel* Mastery = Masteries.FindByPredicate([MasteryId](const FIkkiMasteryLevel& Other) { return Other.Id == MasteryId; });
	return Mastery ? Mastery->Level : 0;
}

FIkkiLoadout IkkiLocalLoadout::Make(const UGameInstance& GameInstance, const TArray<FIkkiItemInstance>& Equipped)
{
	FIkkiLoadout Loadout;
	Loadout.Equipped = Equipped;
	const UIkkiItemCatalog* Catalog = GameInstance.GetSubsystem<UIkkiItemCatalog>();
	const FIkkiItemDefinition* Ship = Catalog ? Catalog->Find(Loadout.GetShipId()) : nullptr;
	Loadout.AircraftClasses = Ship ? IkkiAircraftClass::FromShip(*Ship) : FString();
	// Progression (gardée sur le PC) : niveau et points du pilote.
	if (const UIkkiProgression* Progression = GameInstance.GetSubsystem<UIkkiProgression>())
	{
		Loadout.PilotLevel = Progression->GetLevel();
		for (int32 Index = 0; Index < IkkiStatCount; ++Index)
		{
			Loadout.StatPoints.Add(Progression->GetStatPoints(static_cast<EIkkiStat>(Index)));
		}
	}
	if (const UIkkiSkillOwnership* Owned = GameInstance.GetSubsystem<UIkkiSkillOwnership>())
	{
		Owned->GetOwned(Loadout.AircraftClasses, Loadout.SkillIds, Loadout.SkillRanks);
	}
	if (const UIkkiMasteries* Masteries = GameInstance.GetSubsystem<UIkkiMasteries>())
	{
		Loadout.Masteries = Masteries->GetLevels();
	}
	return Loadout;
}

FIkkiLoadout IkkiLoadoutCheck::Validate(const FIkkiLoadout& Requested, const UGameInstance& GameInstance)
{
	const UIkkiItemCatalog* Catalog = GameInstance.GetSubsystem<UIkkiItemCatalog>();
	constexpr int32 SlotCount = IkkiEquipmentSlotCount;
	auto FindInSlot = [Catalog, &Requested](int32 Type) -> const FIkkiItemDefinition*
	{
		const FIkkiItemDefinition* Item = Catalog && Requested.Equipped.IsValidIndex(Type) ? Catalog->Find(Requested.Equipped[Type].Id) : nullptr;
		return Item && static_cast<int32>(Item->Type) == Type ? Item : nullptr;
	};

	// Le serveur ne garde que ce qui est permis : la classe vient du vaisseau, le reste doit aller avec.
	const FIkkiItemDefinition* Ship = FindInSlot(static_cast<int32>(EIkkiItemType::Ship));
	const FString Classes = Ship ? IkkiAircraftClass::FromShip(*Ship) : FString();

	FIkkiLoadout Checked;
	Checked.AircraftClasses = Classes;
	Checked.Equipped.Init(FIkkiItemInstance(), SlotCount);
	for (int32 Type = 0; Type < SlotCount; ++Type)
	{
		const FIkkiItemDefinition* Item = FindInSlot(Type);
		if (Item && (Item == Ship || Item->FitsClass(Classes)))
		{
			Checked.Equipped[Type] = FIkkiItemInstance(Item->Id, IkkiItemBonusMath::Validate(GameInstance, *Item, Requested.Equipped[Type].Bonuses));
		}
	}
	// Progression : dans les limites des règles (niveau maximum, points gagnés à ce niveau).
	const UIkkiProgressionRules* Rules = GameInstance.GetSubsystem<UIkkiProgressionRules>();
	const int32 MaxLevel = Rules ? Rules->GetMaxLevel() : 1;
	Checked.PilotLevel = FMath::Clamp(Requested.PilotLevel, 1, MaxLevel);
	const int32 MaxPoints = Rules ? Rules->GetPointsAtLevel(Checked.PilotLevel) : 0;
	int32 TotalPoints = 0;
	Checked.StatPoints.Init(0, IkkiStatCount);
	for (int32 Index = 0; Index < IkkiStatCount && Requested.StatPoints.IsValidIndex(Index); ++Index)
	{
		Checked.StatPoints[Index] = FMath::Max(0, Requested.StatPoints[Index]);
		TotalPoints += Checked.StatPoints[Index];
	}
	if (TotalPoints > MaxPoints)
	{
		Checked.StatPoints.Init(0, IkkiStatCount);
	}
	// Compétences : un rang qui existe, de la classe, dont le niveau requis est atteint.
	const UIkkiSkillCatalog* SkillCatalog = GameInstance.GetSubsystem<UIkkiSkillCatalog>();
	for (int32 Index = 0; SkillCatalog && Index < Requested.SkillIds.Num() && Requested.SkillRanks.IsValidIndex(Index); ++Index)
	{
		const int32 Rank = Requested.SkillRanks[Index];
		const FIkkiSkillDefinition* Skill = Rank > 0 ? SkillCatalog->FindRank(Requested.SkillIds[Index], Rank) : nullptr;
		if (Skill && Skill->Rank == Rank && Skill->Level <= Checked.PilotLevel && Skill->FitsClass(Classes))
		{
			Checked.SkillIds.Add(Skill->Id);
			Checked.SkillRanks.Add(Rank);
		}
	}
	// Maîtrises : celles du tableau, une fois chacune, au plus au niveau maximum.
	if (const UIkkiMasteryCatalog* MasteryCatalog = GameInstance.GetSubsystem<UIkkiMasteryCatalog>())
	{
		for (const FIkkiMasteryDefinition& Mastery : MasteryCatalog->GetAll())
		{
			const int32 Level = FMath::Clamp(Requested.GetMasteryLevel(Mastery.Id), 0, MasteryCatalog->GetMaxLevel());
			if (Level > 0)
			{
				FIkkiMasteryLevel& Allowed = Checked.Masteries.AddDefaulted_GetRef();
				Allowed.Id = Mastery.Id;
				Allowed.Level = Level;
			}
		}
	}
	return Checked;
}
