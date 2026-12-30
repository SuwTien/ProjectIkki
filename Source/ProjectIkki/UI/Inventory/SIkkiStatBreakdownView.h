#pragma once

#include "CoreMinimal.h"
#include "Inventory/IkkiStatBreakdown.h"
#include "Widgets/SCompoundWidget.h"

class SVerticalBox;

/**
 * Panneau des stats de l'avion : pour chacune, son total, puis ce qui vient de l'avion, du pilote, des pièces et des buffs en cours, en chiffres
 * et en barre. Avec un essai (Preview), montre les totaux de l'essai et l'écart, en vert ou en rouge.
 */
class PROJECTIKKI_API SIkkiStatBreakdownView : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiStatBreakdownView) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Caption : la phrase sous le titre. Preview vide = pas de comparaison ; sinon mêmes lignes que Current. */
	void Show(const FString& Caption, const TArray<FIkkiStatLine>& Current, const TArray<FIkkiStatLine>& Preview);

private:
	static void AddRow(SVerticalBox& Rows, const FIkkiStatLine& Line, float Change);
	static TSharedRef<SWidget> MakeBar(const FIkkiStatLine& Line);

	FText CaptionText;
	TSharedPtr<SVerticalBox> RowsBox;
};
