#include "World/IkkiZoneCatalog.h"

#include "Core/IkkiCsv.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiZones, Log, All);

namespace
{
	/** Zones.csv : Zone;Nom;Graine;Hauteur;Collines;Plaines;Plateaux;Falaise;CouleurBas;CouleurPente;CouleurHaut;
	 *  LimitePente;LimiteHaut;SoleilHauteur;SoleilDirection;CouleurSoleil;Lumiere;Brume;CouleurBrume;Ville
	 *  (Hauteur et Collines en mètres). */
	enum EZoneColumn : int32
	{
		ZoneColNumber, ZoneColName, ZoneColSeed, ZoneColHeight, ZoneColHills, ZoneColFlat, ZoneColTerraces, ZoneColCliff,
		ZoneColLow, ZoneColSlope, ZoneColHigh, ZoneColSlopeLevel, ZoneColHighLevel, ZoneColSunHeight, ZoneColSunDirection,
		ZoneColSunColor, ZoneColSunIntensity, ZoneColFog, ZoneColFogColor, ZoneColTown, ZoneColumnCount
	};

	/** Portails.csv : Zone;Vers;X;Y (Vers = numéro de zone ou VILLE ; X et Y en mètres depuis le centre). */
	enum EPortalColumn : int32 { PortalColZone, PortalColTo, PortalColX, PortalColY, PortalColumnCount };

	constexpr float ZoneMetersToCm = 100.f;

	FLinearColor ParseZoneColor(const FString& Hex)
	{
		return FLinearColor::FromSRGBColor(FColor::FromHex(Hex));
	}

	struct FIkkiZoneTables
	{
		TArray<FIkkiZoneSettings> Zones;
		TArray<TArray<FIkkiPortalSpot>> Portals;
	};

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
			Zone.bReachableFromTown = Fields[ZoneColTown] == TEXT("1") || Fields[ZoneColTown].Equals(TEXT("oui"), ESearchCase::IgnoreCase);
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
			const int32 ZoneIndex = FCString::Atoi(*Fields[PortalColZone]) - 1;
			const bool bToTown = Fields[PortalColTo].Equals(TEXT("VILLE"), ESearchCase::IgnoreCase);
			const int32 Destination = bToTown ? IkkiZones::Town : FCString::Atoi(*Fields[PortalColTo]) - 1;
			if (!Tables.Portals.IsValidIndex(ZoneIndex) || (!bToTown && !Tables.Zones.IsValidIndex(Destination)))
			{
				UE_LOG(LogIkkiZones, Warning, TEXT("Portails.csv : portail ignoré (%s vers %s)"), *Fields[PortalColZone], *Fields[PortalColTo]);
				continue;
			}
			FIkkiPortalSpot& Spot = Tables.Portals[ZoneIndex].AddDefaulted_GetRef();
			Spot.Position = FVector2D(IkkiCsv::ParseFloat(Fields[PortalColX]), IkkiCsv::ParseFloat(Fields[PortalColY])) * ZoneMetersToCm;
			Spot.Destination = Destination;
		}
	}

	const FIkkiZoneTables& GetZoneTables()
	{
		static const FIkkiZoneTables Tables = []()
		{
			FIkkiZoneTables Result;
			ReadZones(Result);
			ReadPortals(Result);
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

TArray<FIkkiPortalSpot> IkkiZones::GetPortals(int32 Index)
{
	const TArray<TArray<FIkkiPortalSpot>>& Portals = GetZoneTables().Portals;
	return Portals.IsValidIndex(Index) ? Portals[Index] : TArray<FIkkiPortalSpot>();
}
