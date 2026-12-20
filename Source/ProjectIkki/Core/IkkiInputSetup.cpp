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
	StrafeLeft = MakeAction(TEXT("IA_StrafeLeft"), false);
	StrafeRight = MakeAction(TEXT("IA_StrafeRight"), false);
	Boost = MakeAction(TEXT("IA_Boost"), false);
	ToggleHorizon = MakeAction(TEXT("IA_ToggleHorizon"), false);
	Relevel = MakeAction(TEXT("IA_Relevel"), false);
	Quit = MakeAction(TEXT("IA_Quit"), false);

	// Les touches lettres suivent la disposition du clavier : EKeys::Z est la touche Z en AZERTY.
	Context->MapKey(Steer, EKeys::Mouse2D);
	Context->MapKey(Fast, EKeys::Z);
	Context->MapKey(Slow, EKeys::S);
	Context->MapKey(StrafeLeft, EKeys::Q);
	Context->MapKey(StrafeRight, EKeys::D);
	Context->MapKey(Boost, EKeys::SpaceBar);
	Context->MapKey(ToggleHorizon, EKeys::X);
	Context->MapKey(Relevel, EKeys::R);
	Context->MapKey(Quit, EKeys::Escape);
}
