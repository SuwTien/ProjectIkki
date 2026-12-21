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

	/** Classe de l'avion du joueur (C, B, S, T), choisie au hangar. */
	TCHAR GetAircraftClass() const { return AircraftClass; }

	/** Change de classe : l'équipement qui ne convient plus retourne dans le sac (s'il y a de la place). Enregistre. */
	void SetAircraftClass(TCHAR NewClass);

	/** Identifiants montés, une case par type (None = vide). */
	const TArray<FName>& GetEquippedIds() const { return Equipped; }

	/** Vrai si l'objet peut aller dans cette case (une case d'équipement n'accepte que son type et sa classe). */
	bool CanPlace(const FIkkiItemDefinition* Item, const FIkkiSlotRef& Slot) const;

	/** Déplace (ou échange) le contenu de deux cases si c'est permis. Enregistre. */
	bool Move(const FIkkiSlotRef& From, const FIkkiSlotRef& To);

	FIkkiOnInventoryChanged OnChanged;

private:
	FName& At(const FIkkiSlotRef& Slot);
	FName Get(const FIkkiSlotRef& Slot) const;
	void FillWithStarterItems();
	/** Provisoire, en attendant l'achat en boutique (étape 14b) : met dans le sac les objets du jeu qu'on n'a pas encore. */
	void AddMissingCatalogItems();
	int32 FindEmptyBagSlot() const;
	void Load();
	void Save() const;

	TArray<FName> Bag;
	TArray<FName> Equipped;
	TCHAR AircraftClass = IkkiAircraftClass::Default;
};
