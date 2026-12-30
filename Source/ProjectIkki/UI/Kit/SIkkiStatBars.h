#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SVerticalBox;

/** Une stat en barre : sa valeur, celle à laquelle on la compare, et les bouts de la barre. */
struct FIkkiStatBar
{
	FString Name;
	float Value = 0.f;
	FString Unit;
	/** Écrit tel quel à la place de la valeur, sans barre ni écart (« 1 x 1 », « tout droit »). */
	FString Text;
	/** Valeur comparée (avion piloté, pièce montée) ; absente = pas d'écart. */
	TOptional<float> Own;
	/** Valeurs d'une barre vide et d'une barre pleine. */
	FFloatInterval Range = FFloatInterval(0.f, 0.f);
	bool bLowerIsBetter = false;
	/** Signe à l'écran (FIkkiStatDefinition::ShownSign) ; Value et Own restent positives. */
	float ShownSign = 1.f;
	/** Bonus écrit en vert à côté de la valeur, à la place de l'écart. */
	FString Bonus;
	/** Dernière colonne, souvent vide. */
	FString Extra;
	/** Le chiffre de Extra et celui comparé : plus grand en vert, plus petit en rouge. Absent = pas de comparaison. */
	float ExtraValue = 0.f;
	TOptional<float> OwnExtraValue;
	/** Titre écrit au-dessus de la ligne, si elle ouvre un groupe. */
	FString Group;
};

/** Tout ce que montre le panneau. */
struct FIkkiStatBarSheet
{
	FString Title;
	/** Phrase sous le titre : à quoi on compare. */
	FString Caption;
	/** En-têtes de la colonne des valeurs et de la dernière colonne. */
	FString ValueTitle;
	FString ExtraTitle;
	TArray<FIkkiStatBar> Bars;
};

/** Panneau de stats en barres ; l'écart avec la valeur comparée est en vert ou en rouge, sur la barre et en chiffres. */
class PROJECTIKKI_API SIkkiStatBars : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiStatBars) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void Show(const FIkkiStatBarSheet& Sheet);

private:
	static void AddBar(SVerticalBox& Rows, const FIkkiStatBar& Bar);

	TSharedPtr<SVerticalBox> RowsBox;
};
