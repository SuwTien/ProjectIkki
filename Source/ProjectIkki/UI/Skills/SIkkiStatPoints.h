#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiStatDefinition.h"
#include "Widgets/SCompoundWidget.h"

class UGameInstance;
class UIkkiProgression;

/**
 * Panneau de progression (fenêtre K) : niveau et expérience de la classe, points libres
 * (de classe et de joueur), une ligne par stat avec un bouton « + », et un bouton pour rendre les points
 * (au hangar seulement dans les releases).
 * Les points vont à l'armure montée. Tout est relu à chaque image.
 */
class PROJECTIKKI_API SIkkiStatPoints : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiStatPoints) : _GameInstance(nullptr), _AtHangar(false) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
		/** Au hangar : on peut rendre ses points. Ailleurs, seulement hors release (pour tester). */
		SLATE_ARGUMENT(bool, AtHangar)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeStatRow(EIkkiStat Stat);
	FString DescribeLevel() const;
	FString DescribeStat(EIkkiStat Stat) const;
	void AddPoint(EIkkiStat Stat) const;
	void ResetPoints() const;

	UIkkiProgression* GetProgression() const;
	TCHAR GetClass() const;
	FName GetArmorId() const;

	TWeakObjectPtr<UGameInstance> GameInstance;
};
