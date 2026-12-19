#include "Core/IkkiInputSetup.h"

#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"

UInputAction* UIkkiInputSetup::MakeAction(const TCHAR* Name, bool bIsAxis2D)
{
	UInputAction* Action = NewObject<UInputAction>(this, Name);
	Action->ValueType = bIsAxis2D ? EInputActionValueType::Axis2D : EInputActionValueType::Boolean;
	return Action;
}

void UIkkiInputSetup::Build()
{
	Context = NewObject<UInputMappingContext>(this, TEXT("IMC_Ikki"));

	Steer = MakeAction(TEXT("IA_Steer"), true);
	Fast = MakeAction(TEXT("IA_Fast"), false);
	Slow = MakeAction(TEXT("IA_Slow"), false);

	// Les touches lettres suivent la disposition du clavier : EKeys::Z est la touche Z en AZERTY.
	Context->MapKey(Steer, EKeys::Mouse2D);
	Context->MapKey(Fast, EKeys::Z);
	Context->MapKey(Slow, EKeys::S);
}
