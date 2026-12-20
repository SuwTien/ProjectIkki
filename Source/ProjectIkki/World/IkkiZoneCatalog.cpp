#include "World/IkkiZoneCatalog.h"

namespace
{
	TArray<FIkkiZoneSettings> MakeZones()
	{
		TArray<FIkkiZoneSettings> Zones;

		FIkkiZoneSettings& Valley = Zones.AddDefaulted_GetRef();
		Valley.Name = TEXT("Vall\u00E9e verte");
		Valley.Seed = 7;
		Valley.MaxHeight = 200000.f;
		Valley.GroundColor = FLinearColor(0.18f, 0.32f, 0.16f);

		FIkkiZoneSettings& Canyon = Zones.AddDefaulted_GetRef();
		Canyon.Name = TEXT("Canyon rouge");
		Canyon.Seed = 21;
		Canyon.MaxHeight = 260000.f;
		Canyon.GroundColor = FLinearColor(0.42f, 0.2f, 0.1f);

		return Zones;
	}

	const TArray<FIkkiZoneSettings>& GetZones()
	{
		static const TArray<FIkkiZoneSettings> Zones = MakeZones();
		return Zones;
	}
}

int32 IkkiZones::GetCount()
{
	return GetZones().Num();
}

const FIkkiZoneSettings& IkkiZones::Get(int32 Index)
{
	const TArray<FIkkiZoneSettings>& Zones = GetZones();
	return Zones.IsValidIndex(Index) ? Zones[Index] : Zones[0];
}
