#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** Question avant une action qu'on ne peut pas annuler : un titre, une explication, le bouton de l'action et Annuler. */
class PROJECTIKKI_API SIkkiConfirm : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SIkkiConfirm)
		: _CancelText(FText::FromString(TEXT("Annuler")))
	{}
		SLATE_ARGUMENT(FText, Title)
		SLATE_ARGUMENT(FText, Message)
		SLATE_ARGUMENT(FText, ConfirmText)
		SLATE_ARGUMENT(FText, CancelText)
		SLATE_EVENT(FSimpleDelegate, OnConfirm)
		SLATE_EVENT(FSimpleDelegate, OnCancel)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
};
