#include "Town/IkkiShopCatalog.h"

#include "Core/IkkiCsv.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiShops, Log, All);

namespace
{
	enum EShopColumn : int32 { ShopColPlace, ShopColName, ShopColKind, ShopColTypes, ShopColColor, ShopColLook, ShopColumnCount, ShopColPhrase = ShopColumnCount };

	/** Valeur associée à un mot du tableau, ou nullptr si le mot est inconnu. */
	template <typename TValue>
	const TValue* FindShopWord(const TMap<FString, TValue>& Words, const FString& Word)
	{
		return Words.Find(Word.TrimStartAndEnd().ToUpper());
	}

	const TMap<FString, EIkkiShopKind>& GetShopKinds()
	{
		static const TMap<FString, EIkkiShopKind> Kinds = {
			{ TEXT("OBJETS"), EIkkiShopKind::Items }, { TEXT("COMPETENCES"), EIkkiShopKind::Skills }, { TEXT("COFFRE"), EIkkiShopKind::Chest },
			{ TEXT("VENDRE"), EIkkiShopKind::Sell }, { TEXT("ATELIER"), EIkkiShopKind::Workshop }, { TEXT("HANGAR"), EIkkiShopKind::Hangar },
			{ TEXT("WARP"), EIkkiShopKind::Warp }, { TEXT("RAVITAILLEMENT"), EIkkiShopKind::Supply } };
		return Kinds;
	}

	const TMap<FString, EIkkiItemType>& GetShopItemTypes()
	{
		static const TMap<FString, EIkkiItemType> Types = {
			{ TEXT("CANON"), EIkkiItemType::Cannon }, { TEXT("MISSILE"), EIkkiItemType::Missile }, { TEXT("MOTEUR"), EIkkiItemType::Engine },
			{ TEXT("BLINDAGE"), EIkkiItemType::Armor }, { TEXT("ELECTRONIQUE"), EIkkiItemType::Electronics }, { TEXT("MATERIAUX"), EIkkiItemType::Material } };
		return Types;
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
			const EIkkiShopKind* Kind = FindShopWord(GetShopKinds(), Fields[ShopColKind]);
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
			TArray<FString> TypeWords;
			Fields[ShopColTypes].ParseIntoArray(TypeWords, TEXT("+"));
			for (const FString& Word : TypeWords)
			{
				if (const EIkkiItemType* Type = FindShopWord(GetShopItemTypes(), Word))
				{
					Shop.ItemTypes.AddUnique(*Type);
				}
				else
				{
					UE_LOG(LogIkkiShops, Warning, TEXT("Boutiques.csv : type « %s » inconnu (%s)"), *Word, *Shop.Name);
				}
			}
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
