#include "World/IkkiZoneUnlocks.h"

#include "Characters/IkkiCharacterRoster.h"
#include "Engine/GameInstance.h"
#include "World/IkkiZoneCatalog.h"
#include "World/IkkiZoneUnlockSave.h"

bool UIkkiZoneUnlocks::IsUnlocked(int32 Zone) const
{
	if (Zone < 0 || Zone >= IkkiZones::GetCount())
	{
		return false;
	}
	if (IkkiZones::Get(Zone).bOpenFromStart)
	{
		return true;
	}
	const UIkkiZoneUnlockSave* Saved = GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>()->LoadSave<UIkkiZoneUnlockSave>(IkkiCharacterSaves::Zones);
	return Saved && Saved->Zones.Contains(Zone);
}

void UIkkiZoneUnlocks::Unlock(int32 Zone)
{
	if (Zone < 0 || Zone >= IkkiZones::GetCount() || IsUnlocked(Zone))
	{
		return;
	}
	const UIkkiCharacterRoster* Roster = GetGameInstance()->GetSubsystem<UIkkiCharacterRoster>();
	UIkkiZoneUnlockSave* Saved = Roster->LoadOrCreateSave<UIkkiZoneUnlockSave>(IkkiCharacterSaves::Zones);
	Saved->Zones.Add(Zone);
	Roster->StoreSave(Saved, IkkiCharacterSaves::Zones);
}
