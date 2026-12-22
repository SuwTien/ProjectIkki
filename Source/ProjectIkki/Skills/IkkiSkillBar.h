#pragma once

#include "CoreMinimal.h"
#include "Skills/IkkiSkillBarSave.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "IkkiSkillBar.generated.h"

DECLARE_MULTICAST_DELEGATE(FIkkiOnSkillBarChanged);

/**
 * Barre de raccourcis des compétences (touches 1 à 0) : une par classe, gardée sur le PC.
 * La première fois qu'on joue une classe, elle se remplit avec les compétences de la classe.
 */
UCLASS()
class PROJECTIKKI_API UIkkiSkillBar : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 SlotCount = 10;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Compétence de la case (0..9) pour cette classe, ou None. */
	FName GetSlot(TCHAR Class, int32 Index);

	/** Pose une compétence dans une case (None pour la vider). */
	void SetSlot(TCHAR Class, int32 Index, FName SkillId);

	/** Échange deux cases. */
	void SwapSlots(TCHAR Class, int32 IndexA, int32 IndexB);

	FIkkiOnSkillBarChanged OnChanged;

private:
	/** Cases de cette classe (créées et remplies au premier accès). */
	TArray<FName>& GetBar(TCHAR Class);
	void Load();
	void Save() const;
	/** Un autre personnage est choisi : relire sa sauvegarde. */
	void Reload();
	/** Retire de la barre ce que la classe ne peut plus lancer (compétence retirée du tableau ou cachée). */
	void RemoveUnusable(TCHAR Class, TArray<FName>& Slots);

	UPROPERTY()
	TObjectPtr<UIkkiSkillBarSave> Saved;
};
