#include "World/IkkiZoneCatalog.h"

#include "Core/IkkiCsv.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiZones, Log, All);

namespace
{
	/** Zones.csv : Zone;Nom;Graine;Hauteur;Collines;Plaines;Plateaux;Falaise;CouleurBas;CouleurPente;CouleurHaut;
	 *  LimitePente;LimiteHaut;SoleilHauteur;SoleilDirection;CouleurSoleil;Lumiere;Brume;CouleurBrume;Ville;Ouverte;Taille;Niveau;Ordre
	 *  (Hauteur, Collines et Taille en mètres). Avec un Niveau (niveau Unreal), le relief, les couleurs et la lumière
	 *  viennent de lui, pas du tableau. */
	enum EZoneColumn : int32
	{
		ZoneColNumber, ZoneColName, ZoneColSeed, ZoneColHeight, ZoneColHills, ZoneColFlat, ZoneColTerraces, ZoneColCliff,
		ZoneColLow, ZoneColSlope, ZoneColHigh, ZoneColSlopeLevel, ZoneColHighLevel, ZoneColSunHeight, ZoneColSunDirection,
		ZoneColSunColor, ZoneColSunIntensity, ZoneColFog, ZoneColFogColor, ZoneColTown, ZoneColOpen,
		ZoneColSize, ZoneColLevel, ZoneColOrder, ZoneColumnCount
	};

	/** Portails.csv : Zone;Vers;X;Y (Zone et Vers = numéro de zone ou VILLE, Vers = aussi ACCUEIL ; X et Y en mètres depuis le centre). */
	enum EPortalColumn : int32 { PortalColZone, PortalColTo, PortalColX, PortalColY, PortalColumnCount };

	/** Pads.csv : Zone;X;Y;Cap (X et Y en mètres depuis le centre, Cap en degrés). */
	enum EPadColumn : int32 { PadColZone, PadColX, PadColY, PadColYaw, PadColumnCount };

	constexpr float ZoneMetersToCm = 100.f;

	/** Niveau vide du moteur : la zone, la ville ou l'accueil y sont construits par le code. */
	const TCHAR* const ZoneEmptyLevel = TEXT("/Engine/Maps/Entry");

	FLinearColor ParseZoneColor(const FString& Hex)
	{
		return FLinearColor::FromSRGBColor(FColor::FromHex(Hex));
	}

	/** Case oui/non : 1 ou oui. */
	bool ParseZoneFlag(const FString& Field)
	{
		return Field == TEXT("1") || Field.Equals(TEXT("oui"), ESearchCase::IgnoreCase);
	}

	struct FIkkiZoneTables
	{
		TArray<FIkkiZoneSettings> Zones;
		TArray<TArray<FIkkiPortalSpot>> Portals;
		TArray<FIkkiPortalSpot> TownPortals;
		TArray<TArray<FIkkiPadSpot>> Pads;
	};

	/** Case Zone ou Vers de Portails.csv : numéro à partir de 1, VILLE ou ACCUEIL. */
	int32 ParsePlace(const FString& Field)
	{
		if (Field.Equals(TEXT("VILLE"), ESearchCase::IgnoreCase))
		{
			return IkkiZones::Town;
		}
		if (Field.Equals(TEXT("ACCUEIL"), ESearchCase::IgnoreCase))
		{
			return IkkiZones::Menu;
		}
		const int32 Number = FCString::Atoi(*Field);
		return Number > 0 ? Number - 1 : IkkiZones::NoZone;
	}

	void ReadZones(FIkkiZoneTables& Tables)
	{
		TArray<TArray<FString>> Rows;
		IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Zones.csv")), Rows);
		for (const TArray<FString>& Fields : Rows)
		{
			if (Fields.Num() < ZoneColumnCount || Fields[ZoneColName].IsEmpty())
			{
				continue;
			}
			FIkkiZoneSettings& Zone = Tables.Zones.AddDefaulted_GetRef();
			Zone.Name = Fields[ZoneColName];
			Zone.Seed = FCString::Atoi(*Fields[ZoneColSeed]);
			Zone.MaxHeight = IkkiCsv::ParseFloat(Fields[ZoneColHeight]) * ZoneMetersToCm;
			Zone.HillSize = FMath::Max(1000.f, IkkiCsv::ParseFloat(Fields[ZoneColHills]) * ZoneMetersToCm);
			Zone.FlatAmount = IkkiCsv::ParseFloat(Fields[ZoneColFlat]);
			Zone.Terraces = FMath::Max(0, FCString::Atoi(*Fields[ZoneColTerraces]));
			Zone.CliffWidth = FMath::Clamp(IkkiCsv::ParseFloat(Fields[ZoneColCliff]), 0.02f, 1.f);
			Zone.LowColor = ParseZoneColor(Fields[ZoneColLow]);
			Zone.SlopeColor = ParseZoneColor(Fields[ZoneColSlope]);
			Zone.HighColor = ParseZoneColor(Fields[ZoneColHigh]);
			Zone.SlopeLevel = IkkiCsv::ParseFloat(Fields[ZoneColSlopeLevel]);
			Zone.HighLevel = IkkiCsv::ParseFloat(Fields[ZoneColHighLevel]);
			Zone.SunHeight = IkkiCsv::ParseFloat(Fields[ZoneColSunHeight]);
			Zone.SunDirection = IkkiCsv::ParseFloat(Fields[ZoneColSunDirection]);
			Zone.SunColor = ParseZoneColor(Fields[ZoneColSunColor]);
			Zone.SunIntensity = IkkiCsv::ParseFloat(Fields[ZoneColSunIntensity]);
			Zone.FogDensity = FMath::Max(0.f, IkkiCsv::ParseFloat(Fields[ZoneColFog]));
			Zone.FogColor = ParseZoneColor(Fields[ZoneColFogColor]);
			Zone.bReachableFromTown = ParseZoneFlag(Fields[ZoneColTown]);
			Zone.bOpenFromStart = ParseZoneFlag(Fields[ZoneColOpen]);
			if (const float Size = IkkiCsv::ParseFloat(Fields[ZoneColSize]); Size > 0.f)
			{
				Zone.Size = Size * ZoneMetersToCm;
			}
			Zone.LevelPath = Fields[ZoneColLevel];
			Zone.Order = FCString::Atoi(*Fields[ZoneColOrder]);
		}
		if (Tables.Zones.IsEmpty())
		{
			// Fichier absent ou vide : une zone par défaut, pour que le jeu démarre quand même.
			UE_LOG(LogIkkiZones, Warning, TEXT("Data/Zones.csv vide ou absent : zone par défaut"));
			Tables.Zones.AddDefaulted_GetRef().Name = TEXT("Zone");
		}
	}

	void ReadPortals(FIkkiZoneTables& Tables)
	{
		Tables.Portals.SetNum(Tables.Zones.Num());
		TArray<TArray<FString>> Rows;
		IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Portails.csv")), Rows);
		for (const TArray<FString>& Fields : Rows)
		{
			if (Fields.Num() < PortalColumnCount)
			{
				continue;
			}
			const int32 Place = ParsePlace(Fields[PortalColZone]);
			const int32 Destination = ParsePlace(Fields[PortalColTo]);
			const bool bPlaceExists = Place == IkkiZones::Town || Tables.Portals.IsValidIndex(Place);
			const bool bDestinationExists = Destination == IkkiZones::Town || Destination == IkkiZones::Menu || Tables.Zones.IsValidIndex(Destination);
			if (!bPlaceExists || !bDestinationExists || Place == Destination)
			{
				UE_LOG(LogIkkiZones, Warning, TEXT("Portails.csv : portail ignoré (%s vers %s)"), *Fields[PortalColZone], *Fields[PortalColTo]);
				continue;
			}
			FIkkiPortalSpot& Spot = (Place == IkkiZones::Town ? Tables.TownPortals : Tables.Portals[Place]).AddDefaulted_GetRef();
			Spot.Position = FVector2D(IkkiCsv::ParseFloat(Fields[PortalColX]), IkkiCsv::ParseFloat(Fields[PortalColY])) * ZoneMetersToCm;
			Spot.Destination = Destination;
		}
	}

	void ReadPads(FIkkiZoneTables& Tables)
	{
		Tables.Pads.SetNum(Tables.Zones.Num());
		TArray<TArray<FString>> Rows;
		IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Pads.csv")), Rows);
		for (const TArray<FString>& Fields : Rows)
		{
			const int32 Zone = Fields.Num() >= PadColumnCount ? ParsePlace(Fields[PadColZone]) : IkkiZones::NoZone;
			if (Tables.Pads.IsValidIndex(Zone))
			{
				FIkkiPadSpot& Spot = Tables.Pads[Zone].AddDefaulted_GetRef();
				Spot.Position = FVector2D(IkkiCsv::ParseFloat(Fields[PadColX]), IkkiCsv::ParseFloat(Fields[PadColY])) * ZoneMetersToCm;
				Spot.Yaw = IkkiCsv::ParseFloat(Fields[PadColYaw]);
			}
		}
	}

	const FIkkiZoneTables& GetZoneTables()
	{
		static const FIkkiZoneTables Tables = []()
		{
			FIkkiZoneTables Result;
			ReadZones(Result);
			ReadPortals(Result);
			ReadPads(Result);
			UE_LOG(LogIkkiZones, Log, TEXT("%d zones lues"), Result.Zones.Num());
			return Result;
		}();
		return Tables;
	}
}

int32 IkkiZones::GetCount()
{
	return GetZoneTables().Zones.Num();
}

const FIkkiZoneSettings& IkkiZones::Get(int32 Index)
{
	const TArray<FIkkiZoneSettings>& Zones = GetZoneTables().Zones;
	return Zones.IsValidIndex(Index) ? Zones[Index] : Zones[0];
}

FString IkkiZones::GetLevelPath(int32 Destination)
{
	const TArray<FIkkiZoneSettings>& Zones = GetZoneTables().Zones;
	return Zones.IsValidIndex(Destination) && Zones[Destination].HasLevel() ? Zones[Destination].LevelPath : FString(ZoneEmptyLevel);
}

int32 IkkiZones::FindByLevel(const UWorld* World)
{
	// Dans l'éditeur, le nom du niveau porte un préfixe (UEDPIE_0_) : on l'enlève.
	const FString Current = World ? UWorld::RemovePIEPrefix(World->GetOutermost()->GetName()) : FString();
	const int32 Found = GetZoneTables().Zones.IndexOfByPredicate([&Current](const FIkkiZoneSettings& Zone)
	{
		return Zone.HasLevel() && Zone.LevelPath == Current;
	});
	return Found == INDEX_NONE ? NoZone : Found;
}

FString IkkiZones::GetDestinationName(int32 Destination)
{
	switch (Destination)
	{
	case Town: return TEXT("Ville");
	case Menu: return TEXT("Accueil");
	default: return Get(Destination).Name;
	}
}

TArray<FIkkiPortalSpot> IkkiZones::GetPortals(int32 Index)
{
	if (Index == Town)
	{
		return GetZoneTables().TownPortals;
	}
	const TArray<TArray<FIkkiPortalSpot>>& Portals = GetZoneTables().Portals;
	return Portals.IsValidIndex(Index) ? Portals[Index] : TArray<FIkkiPortalSpot>();
}

TArray<FIkkiPadSpot> IkkiZones::GetPads(int32 Index)
{
	const TArray<TArray<FIkkiPadSpot>>& Pads = GetZoneTables().Pads;
	return Pads.IsValidIndex(Index) ? Pads[Index] : TArray<FIkkiPadSpot>();
}
