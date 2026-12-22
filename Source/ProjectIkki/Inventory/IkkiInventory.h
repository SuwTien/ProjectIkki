#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiItemDefinition.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiInventory.generated.h"

/** Une case : du sac (Index 0..BagSize-1) ou d'équipement (Index = type d'objet). */
struct FIkkiSlotRef
{
	bool bEquipment = false;
	int32 Index = 0;
};

DECLARE_MULTICAST_DELEGATE(FIkkiOnInventoryChanged);

/**
 * Inventaire du personnage choisi (UIkkiCharacterRoster) : un sac de cases et une case d'équipement par type (canon, missile, moteur,
 * blindage, électronique). Gardé sur le PC entre les parties. Local pour l'instant ; le serveur
 * en sera responsable quand les objets changeront les stats en ligne.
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

	/** Classe de l'avion (C, B, S, T) : celle de l'armure montée ; 0 sans armure. */
	TCHAR GetAircraftClass() const;

	/** Vrai si l'objet peut être monté avec l'armure actuelle (une armure va toujours). */
	bool FitsAircraft(const FIkkiItemDefinition& Item) const;


	/** Crédits du joueur (gardés sur le PC). */
	int32 GetCredits() const { return Credits; }
	void AddCredits(int32 Amount);

	/** Nombre d'objets d'une case (un matériau s'empile ; tout autre objet compte 1 ; case vide = 0). */
	int32 GetCount(const FIkkiSlotRef& Slot) const;

	/** Nombre total de cet objet dans le sac. */
	int32 CountOf(FName ItemId) const;

	/** Range des objets dans le sac (matériaux empilés jusqu'à MaxStack). Faux s'il n'y a pas eu la place pour tout. */
	bool AddItem(FName ItemId, int32 Quantity = 1);

	/** Vrai si Quantity exemplaires de cet objet peuvent entrer dans le sac. */
	bool HasRoomFor(FName ItemId, int32 Quantity) const;

	/** Retire des objets du sac (rien si on n'en a pas assez). */
	bool RemoveItems(FName ItemId, int32 Quantity);

	/** Taille maximale d'une pile de matériaux. */
	static constexpr int32 MaxStack = 99;

	enum class EBuyResult : uint8 { Bought, NotEnoughCredits, BagFull };

	/** Achète un objet : retire son prix et le range dans le sac. */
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
		FName Id;
		int32 Price = 0;
	};

	/** Nombre d'objets vendus gardés pour être récupérés (les plus anciens sortent). */
	static constexpr int32 MaxSoldItems = 20;

	/** Objets vendus pendant cette partie, le plus récent en premier. Vidé en quittant le jeu. */
	const TArray<FSoldItem>& GetSoldItems() const { return SoldItems; }

	/** Récupère un objet vendu : rend son prix de vente et le remet dans le sac. */
	EBuyResult BuyBack(int32 SoldIndex);

	/** Identifiants montés, une case par type (None = vide). */
	const TArray<FName>& GetEquippedIds() const { return Equipped; }

	/** Vrai si l'objet peut aller dans cette case (une case d'équipement n'accepte que son type et la classe de l'armure). */
	bool CanPlace(const FIkkiItemDefinition* Item, const FIkkiSlotRef& Slot) const;

	/**
	 * Déplace (ou échange) le contenu de deux cases si c'est permis. Enregistre.
	 * La case armure (qui donne la classe) ne change qu'au hangar (bArmorChangeAllowed), et seulement
	 * contre une autre armure : il y en a toujours une. Le moteur et l'électronique qui ne vont plus
	 * avec la nouvelle armure retournent dans le sac.
	 */
	bool Move(const FIkkiSlotRef& From, const FIkkiSlotRef& To, bool bArmorChangeAllowed);

	FIkkiOnInventoryChanged OnChanged;

private:
	TArray<FSoldItem> SoldItems;

	FName& At(const FIkkiSlotRef& Slot);
	FName Get(const FIkkiSlotRef& Slot) const;
	/** Échange le contenu de deux cases (identifiant et nombre). */
	void SwapSlots(const FIkkiSlotRef& A, const FIkkiSlotRef& B);
	void SetCount(const FIkkiSlotRef& Slot, int32 Count);
	bool IsStackable(FName ItemId) const;
	void FillWithStarterItems();
	int32 FindEmptyBagSlot() const;
	const FIkkiItemDefinition* GetEquipped(EIkkiItemType Type) const;
	/** Démonte vers le sac ce qui ne va pas avec l'armure (sac plein = reste monté, sans effet). */
	void UnequipUnfitItems();
	/** Une armure est toujours montée : sinon, prend une du sac (de préférence de cette classe). */
	void EnsureArmorMounted(TCHAR PreferredClass);
	static bool IsArmorSlot(const FIkkiSlotRef& Slot);
	void Load();
	/** Un autre personnage est choisi : son inventaire remplace celui-ci. */
	void Reload();
	void Save() const;

	TArray<FName> Bag;
	/** Nombre d'objets de chaque case du sac (> 1 seulement pour les matériaux). */
	TArray<int32> BagCounts;
	TArray<FName> Equipped;
	int32 Credits = 0;
};
