#pragma once

#include "CoreMinimal.h"
#include "Characters/IkkiRosterSave.h"
#include "Kismet/GameplayStatics.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiCharacterRoster.generated.h"

/** Sauvegardes propres à chaque personnage. Toute nouvelle sauvegarde de ce genre s'ajoute ici, et dans All. */
namespace IkkiCharacterSaves
{
	inline const TCHAR* const Inventory = TEXT("IkkiInventory");
	inline const TCHAR* const Progression = TEXT("IkkiProgression");
	inline const TCHAR* const Skills = TEXT("IkkiSkills");
	inline const TCHAR* const SkillBar = TEXT("IkkiSkillBar");
	inline const TCHAR* const Place = TEXT("IkkiPlace");
	inline const TCHAR* const Zones = TEXT("IkkiZones");
	inline const TCHAR* const Condition = TEXT("IkkiCondition");
	inline const TCHAR* const Masteries = TEXT("IkkiMasteries");

	inline const TCHAR* const All[] = { Inventory, Progression, Skills, SkillBar, Place, Zones, Condition, Masteries };
}

DECLARE_MULTICAST_DELEGATE(FIkkiOnCharacterChanged);

/**
 * Personnages du joueur, gardés sur son PC : créer, choisir (le dernier choisi est mémorisé), remettre à zéro, effacer.
 * Chaque personnage a sa propre progression : l'inventaire, les niveaux et les compétences lisent et écrivent
 * leurs sauvegardes à travers cette classe, et se relisent à OnCharacterChanged.
 * Le personnage numéro 0 garde les noms de fichiers d'avant les personnages : le premier créé reprend l'ancienne partie.
 */
UCLASS()
class PROJECTIKKI_API UIkkiCharacterRoster : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxCharacters = 8;
	static constexpr int32 MaxNameLength = 16;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	const TArray<FIkkiCharacter>& GetAll() const { return Saved->Characters; }

	/** Personnage choisi, ou nullptr s'il n'y en a aucun. */
	const FIkkiCharacter* GetActive() const;

	bool IsFull() const { return Saved->Characters.Num() >= MaxCharacters; }

	/** Ce qui empêche de prendre ce nom ; texte vide = nom accepté. */
	FText GetNameError(const FString& Name) const;

	/** Crée un personnage et le choisit. Faux si le nom est refusé ou la liste pleine. */
	bool Create(const FString& Name, FName LookId);

	void Select(int32 Id);

	/** Remet à zéro la progression du personnage choisi ; il garde son nom et son apparence. */
	void ResetActive();

	/** Efface le personnage choisi et sa progression. */
	void EraseActive();

	/** Sauvegarde du personnage choisi (BaseName : IkkiCharacterSaves), ou nullptr. */
	template <typename TSave>
	TSave* LoadSave(const TCHAR* BaseName) const
	{
		return Cast<TSave>(UGameplayStatics::LoadGameFromSlot(GetSlotFor(BaseName), 0));
	}

	template <typename TSave>
	TSave* LoadOrCreateSave(const TCHAR* BaseName) const
	{
		TSave* Existing = LoadSave<TSave>(BaseName);
		return Existing ? Existing : Cast<TSave>(UGameplayStatics::CreateSaveGameObject(TSave::StaticClass()));
	}

	void StoreSave(USaveGame* Save, const TCHAR* BaseName) const;

	/** Un autre personnage est choisi, ou sa progression est remise à zéro : tout relire. */
	FIkkiOnCharacterChanged OnCharacterChanged;

private:
	FString GetSlotFor(const TCHAR* BaseName) const;
	void DeleteActiveSaves() const;
	void SaveRoster() const;

	UPROPERTY()
	TObjectPtr<UIkkiRosterSave> Saved;
};
