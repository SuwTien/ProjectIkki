#include "Town/IkkiShopCatalog.h"

#include "Core/IkkiCsv.h"
#include "Inventory/IkkiItemCatalog.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiShops, Log, All);

namespace
{
	enum EShopColumn : int32 { ShopColPlace, ShopColName, ShopColKind, ShopColTypes, ShopColColor, ShopColLook, ShopColumnCount, ShopColPhrase = ShopColumnCount };

	const TMap<FString, EIkkiShopKind>& GetShopKinds()
	{
		static const TMap<FString, EIkkiShopKind> Kinds = {
			{ TEXT("OBJETS"), EIkkiShopKind::Items }, { TEXT("COMPETENCES"), EIkkiShopKind::Skills }, { TEXT("COFFRE"), EIkkiShopKind::Chest },
			{ TEXT("VENDRE"), EIkkiShopKind::Sell }, { TEXT("ATELIER"), EIkkiShopKind::Workshop }, { TEXT("HANGAR"), EIkkiShopKind::Hangar },
			{ TEXT("WARP"), EIkkiShopKind::Warp }, { TEXT("RAVITAILLEMENT"), EIkkiShopKind::Supply }, { TEXT("ENCHANTEMENT"), EIkkiShopKind::Enchant } };
		return Kinds;
	}

	TArray<FIkkiTownShop> ReadShops()
	{
		TArray<FIkkiTownShop> Shops;
		TArray<TArray<FString>> Rows;
		IkkiCsv::ReadRows(IkkiCsv::GetDataPath(TEXT("Boutiques.csv")), Rows);
		for (const TArray<FString>& Fields : Rows)
		{
			if (Fields.Num() < ShopColumnCount || Fields[ShopColName].IsEmpty())
			{
				continue;
			}
			const int32 Place = FCString::Atoi(*Fields[ShopColPlace]);
			const EIkkiShopKind* Kind = GetShopKinds().Find(Fields[ShopColKind].TrimStartAndEnd().ToUpper());
			if (!Kind || Shops.ContainsByPredicate([Place](const FIkkiTownShop& Other) { return Other.Place == Place; }))
			{
				UE_LOG(LogIkkiShops, Warning, TEXT("Boutiques.csv : « %s » ignorée (genre inconnu ou place %d déjà prise)"), *Fields[ShopColName], Place);
				continue;
			}

			FIkkiTownShop& Shop = Shops.AddDefaulted_GetRef();
			Shop.Place = Place;
			Shop.Name = Fields[ShopColName];
			Shop.Kind = *Kind;
			Shop.Color = FLinearColor::FromSRGBColor(FColor::FromHex(Fields[ShopColColor]));
			Shop.LookId = FName(*Fields[ShopColLook]);
			// Colonne facultative.
			Shop.Phrase = Fields.IsValidIndex(ShopColPhrase) ? Fields[ShopColPhrase] : FString();
			// « ELECTRONIQUE+MATERIAUX » : plusieurs types dans la même boutique.
			Shop.ItemTypes = UIkkiItemCatalog::ReadTypes(Fields[ShopColTypes]);
		}
		UE_LOG(LogIkkiShops, Log, TEXT("%d boutiques lues"), Shops.Num());
		return Shops;
	}
}

const TArray<FIkkiTownShop>& IkkiShops::GetAll()
{
	static const TArray<FIkkiTownShop> Shops = ReadShops();
	return Shops;
}

const FIkkiTownShop* IkkiShops::FindAt(int32 Place)
{
	return GetAll().FindByPredicate([Place](const FIkkiTownShop& Shop) { return Shop.Place == Place; });
}
