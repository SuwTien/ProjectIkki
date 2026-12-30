#pragma once

#include "CoreMinimal.h"
#include "Data/IkkiStatDefinition.h"
#include "UI/Kit/IkkiInfoCard.h"
#include "Widgets/SCompoundWidget.h"

class UGameInstance;
class UIkkiProgression;

/**
 * Panneau de progression (onglet Niveau et stats) : niveau et expérience du pilote, points à placer,
 * une ligne par stat, avec le nombre de points placés entre « − » et « + » : « + » est gratuit, « − » reprend un point (payant, au hangar seulement dans les releases :
 * prix dans Data/Reprise.csv ; cliquables seulement quand le bouton Restat est enfoncé).
 * Ce que rapportent les points dans le vaisseau piloté est dans la fiche au survol (IkkiStatPointInfo). Tout est relu à chaque image.
 */
class PROJECTIKKI_API SIkkiStatPoints : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiStatPoints) : _GameInstance(nullptr), _AtHangar(false) {}
		SLATE_ARGUMENT(UGameInstance*, GameInstance)
		/** Au hangar : on peut reprendre des points. Ailleurs, seulement hors release (pour tester). */
		SLATE_ARGUMENT(bool, AtHangar)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeStatRow(EIkkiStat Stat);
	FString DescribeLevel() const;
	TOptional<FIkkiInfoCard> MakeInfo(EIkkiStat Stat) const;
	FString DescribeRefund() const;
	void AddPoint(EIkkiStat Stat);
	void RefundPoint(EIkkiStat Stat);

	UIkkiProgression* GetProgression() const;

	TWeakObjectPtr<UGameInstance> GameInstance;
	bool bCanRefund = false;
	/** Bouton Restat enfoncé : les « − » (payants) deviennent cliquables. Évite de payer par erreur. */
	bool bRestatMode = false;
	/** Dernier refus (« pas assez de crédits »), effacé au clic suivant. */
	FString Feedback;
};
