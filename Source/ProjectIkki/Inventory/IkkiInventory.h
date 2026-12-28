#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemDefinition.h"
#include "Inventory/IkkiItemBag.h"
#include "Inventory/IkkiOwnedShip.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiInventory.generated.h"

class UIkkiInventorySave;

/** Où se trouve une case. */
enum class EIkkiSlotPlace : uint8 { Bag, Equipment, Chest };

/** Une case : du sac (Index 0..BagSize-1), d'équipement (Index = type d'objet) ou du coffre commun (UIkkiChest). */
struct FIkkiSlotRef
{
	EIkkiSlotPlace Place = EIkkiSlotPlace::Bag;
	int32 Index = 0;

	bool IsEquipment() const { return Place == EIkkiSlotPlace::Equipment; }
	bool operator==(const FIkkiSlotRef& Other) const { return Place == Other.Place && Index == Other.Index; }
};

DECLARE_MULTICAST_DELEGATE(FIkkiOnInventoryChanged);

/**
 * Inventaire du personnage choisi (UIkkiCharacterRoster) : un sac de cases, ses vaisseaux achetés, et une case d'équipement
 * par type de pièce (canon, missile, moteur, électronique) sur le vaisseau piloté. Gardé sur le PC entre les parties.
 * Local pour l'instant ; le serveur en sera responsable quand les objets changeront les stats en ligne.
 */
UCLASS()
class PROJECTIKKI_API UIkkiInventory : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 BagColumns = 6;
	static constexpr int32 BagRows = 5;
	static constexpr int32 BagSize = BagColumns * BagRows;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Objet de cette case, ou nullptr si elle est vide. */
	const FIkkiItemDefinition* GetItem(const FIkkiSlotRef& Slot) const;

	/** L'exemplaire de cette case, avec ses bonus (vide si la case l'est). */
	FIkkiItemInstance GetInstance(const FIkkiSlotRef& Slot) const;

	/** Remplace les bonus de l'exemplaire d'une case (IkkiEnchanting). Enregistre et prévient. */
	void SetBonuses(const FIkkiSlotRef& Slot, const FIkkiItemBonuses& Bonuses);

	/** Classe de l'avion (C, B, S, T) : celle du vaisseau piloté ; 0 sans vaisseau. */
	FString GetAircraftClasses() const;

	/** Vrai si l'objet peut être monté sur le vaisseau piloté. */
	bool FitsAircraft(const FIkkiItemDefinition& Item) const;

	/** Crédits du joueur (gardés sur le PC). */
	int32 GetCredits() const { return Credits; }
	void AddCredits(int32 Amount);

	/** Nombre d'objets d'une case (un matériau s'empile ; tout autre objet compte 1 ; case vide = 0). */
	int32 GetCount(const FIkkiSlotRef& Slot) const;

	/** Nombre total de cet objet dans le sac. */
	int32 CountOf(FName ItemId) const;

	/** Range des objets dans le sac (matériaux empilés jusqu'à MaxStack). Faux s'il n'y a pas eu la place pour tout. */
	bool AddItem(const FIkkiItemInstance& Item, int32 Quantity = 1);

	/** Vrai si Quantity exemplaires de cet objet peuvent entrer dans le sac. */
	bool HasRoomFor(FName ItemId, int32 Quantity) const;

	/** Retire des objets du sac (rien si on n'en a pas assez). */
	bool RemoveItems(FName ItemId, int32 Quantity);

	enum class EBuyResult : uint8 { Bought, NotEnoughCredits, BagFull, LevelTooLow, AlreadyOwned };

	/** Achète un objet : retire son prix et le range dans le sac (un vaisseau va au hangar, livré avec ses pièces de base ; il ne s'achète qu'une fois). */
	EBuyResult Buy(const FIkkiItemDefinition& Item);

	/** Part du prix rendue à la revente. */
	static constexpr float SellPriceFraction = 0.5f;

	/** Prix de revente d'un exemplaire (moitié du prix, au moins 1). */
	static int32 GetSellPrice(const FIkkiItemDefinition& Item);

	/** Vend un exemplaire d'une case du sac (pas l'équipement) et le note dans les objets vendus. Renvoie les crédits gagnés (0 = rien vendu). */
	int32 SellOne(const FIkkiSlotRef& Slot);

	/** Objet vendu, récupérable au prix où il a été vendu (la vente est annulée). */
	struct FSoldItem
	{
		FIkkiItemInstance Item;
		int32 Price = 0;
	};

	/** Nombre d'objets vendus gardés pour être récupérés (les plus anciens sortent). */
	static constexpr int32 MaxSoldItems = 20;

	/** Objets vendus pendant cette partie, le plus récent en premier. Vidé en quittant le jeu. */
	const TArray<FSoldItem>& GetSoldItems() const { return SoldItems; }

	/** Récupère un objet vendu : rend son prix de vente et le remet dans le sac. */
	EBuyResult BuyBack(int32 SoldIndex);

	/** Pièces montées, une case par type, vaisseau compris (None = vide). */
	const TArray<FIkkiItemInstance>& GetEquippedItems() const { return Equipped; }
	/** Vrai si un exemplaire de cet objet est monté. */
	bool IsEquipped(FName ItemId) const;

	/** Vrai si l'objet peut aller dans cette case (une case d'équipement n'accepte que son type et la classe du vaisseau, qui lui ne change que par PilotShip). */
	bool CanPlace(const FIkkiItemDefinition* Item, const FIkkiSlotRef& Slot) const;

	/**
	 * Déplace (ou échange) le contenu de deux cases si c'est permis. Enregistre.
	 * Un vaisseau trouvé dans le coffre (ancienne armure) part au hangar.
	 */
	bool Move(const FIkkiSlotRef& From, const FIkkiSlotRef& To);

	/** Range le contenu d'une case du sac dans le coffre commun, ou l'inverse. Faux s'il n'y a plus de place en face. Un vaisseau du coffre va au hangar. */
	bool Transfer(const FIkkiSlotRef& From);

	// Vaisseaux achetés (IkkiInventoryShips.cpp).

	/**
	 * Vaisseaux du personnage, dans l'ordre d'achat. Un modèle ne s'achète qu'une fois, mais une ancienne sauvegarde peut en avoir plusieurs exemplaires :
	 * un exemplaire se désigne par sa place dans cette liste. Pour leurs pièces, passer par GetShipParts.
	 */
	const TArray<FIkkiOwnedShip>& GetShips() const { return Ships; }
	/** Place du vaisseau piloté dans GetShips (INDEX_NONE sans vaisseau), et son identifiant. */
	int32 GetCurrentShipIndex() const { return CurrentShip; }
	FName GetCurrentShipId() const;
	/** Nombre d'exemplaires de ce vaisseau au hangar. */
	int32 CountShips(FName ShipId) const;

	/** Pièces montées sur un vaisseau acheté, une case par type (None = vide). */
	TArray<FIkkiItemInstance> GetShipParts(int32 ShipIndex) const;

	/** Vrai si le pilote a le niveau que demande cet objet pour l'acheter. */
	bool HasLevelFor(const FIkkiItemDefinition& Item) const;

	/** Prend un autre vaisseau acheté ; le précédent garde ses pièces. En ville seulement : c'est à l'appelant d'y veiller. */
	bool PilotShip(int32 ShipIndex);

	FIkkiOnInventoryChanged OnChanged;

private:
	TArray<FSoldItem> SoldItems;

	/** Le sac ou le coffre commun. */
	FIkkiItemBag& GetBag(EIkkiSlotPlace Place);
	const FIkkiItemBag& GetBag(EIkkiSlotPlace Place) const;
	bool IsValidSlot(const FIkkiSlotRef& Slot) const;
	FName Get(const FIkkiSlotRef& Slot) const { return GetInstance(Slot).Id; }
	/** Échange le contenu de deux cases (exemplaire et nombre). */
	void SwapSlots(const FIkkiSlotRef& A, const FIkkiSlotRef& B);
	void Set(const FIkkiSlotRef& Slot, const FIkkiItemInstance& Item, int32 Count);
	/** Enregistre après un changement entre ces deux cases (le coffre aussi s'il est touché) et prévient. */
	void SaveSlots(const FIkkiSlotRef& A, const FIkkiSlotRef& B);
	const FIkkiItemDefinition* GetEquipped(EIkkiItemType Type) const;
	EBuyResult BuyShip(const FIkkiItemDefinition& Ship);
	/** Place du premier exemplaire de ce vaisseau, ou INDEX_NONE. */
	int32 FindShip(FName ShipId) const;
	/** Ajoute un vaisseau au hangar, sans pièce. */
	FIkkiOwnedShip& AddShip(const FIkkiItemInstance& Ship);
	/** Remplit les cases vides avec les pièces de base du vaisseau : par type, la plus haute qui ne dépasse pas son niveau (la première de la liste à égalité). */
	void FitStandardParts(FIkkiOwnedShip& Ship, const FIkkiItemDefinition& Definition) const;
	/** Remplit les cases vides avec les pièces du sac qui conviennent. */
	void FitPartsFromBag(FIkkiOwnedShip& Ship, const FIkkiItemDefinition& Definition);
	/** Recopie les pièces montées dans la fiche du vaisseau piloté. */
	void StoreCurrentShip();
	/** Après le sac et l'équipement : relit les vaisseaux, et convertit ceux des anciennes sauvegardes. */
	void LoadShips(const UIkkiInventorySave* Saved);
	/** Une pièce montée qui ne va plus à la classe de son vaisseau (liste d'objets changée) va dans le sac, et celle de base la remplace. Vrai s'il y en avait. */
	bool ReplaceMisfitParts();
	/** Les armures du sac des anciennes sauvegardes deviennent des vaisseaux. Vrai s'il y en avait. */
	bool ConvertShipsInBag();
	/** Aucun vaisseau piloté : en prend un (offert s'il n'y en a pas), de préférence de cette classe. */
	void MountFirstShip(TCHAR WantedClass);
	void Load();
	/** Un autre personnage est choisi : son inventaire remplace celui-ci. */
	void Reload();
	void Save();

	FIkkiItemBag Bag;
	/** Pièces du vaisseau piloté ; sa fiche dans Ships est remise à jour par StoreCurrentShip. */
	TArray<FIkkiItemInstance> Equipped;
	TArray<FIkkiOwnedShip> Ships;
	/** Place du vaisseau piloté dans Ships. */
	int32 CurrentShip = INDEX_NONE;
	int32 Credits = 0;
};
