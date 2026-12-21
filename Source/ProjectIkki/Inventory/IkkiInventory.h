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
 * Inventaire du joueur : un sac de cases et une case d'équipement par type (canon, missile, moteur,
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

	/** Range un objet dans la première case libre du sac. Faux si le sac est plein. */
	bool AddItem(FName ItemId);

	enum class EBuyResult : uint8 { Bought, NotEnoughCredits, BagFull };

	/** Achète un objet : retire son prix et le range dans le sac. */
	EBuyResult Buy(const FIkkiItemDefinition& Item);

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
	FName& At(const FIkkiSlotRef& Slot);
	FName Get(const FIkkiSlotRef& Slot) const;
	void FillWithStarterItems();
	int32 FindEmptyBagSlot() const;
	const FIkkiItemDefinition* GetEquipped(EIkkiItemType Type) const;
	/** Démonte vers le sac ce qui ne va pas avec l'armure (sac plein = reste monté, sans effet). */
	void UnequipUnfitItems();
	/** Une armure est toujours montée : sinon, prend une du sac (de préférence de cette classe). */
	void EnsureArmorMounted(TCHAR PreferredClass);
	static bool IsArmorSlot(const FIkkiSlotRef& Slot);
	void Load();
	void Save() const;

	TArray<FName> Bag;
	TArray<FName> Equipped;
	int32 Credits = 0;
};
