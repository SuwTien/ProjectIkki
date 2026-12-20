#include "Core/IkkiInputSetup.h"

#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"

UInputAction* UIkkiInputSetup::MakeAction(const TCHAR* Name, EInputActionValueType ValueType)
{
	UInputAction* Action = NewObject<UInputAction>(this, Name);
	Action->ValueType = ValueType;
	return Action;
}

void UIkkiInputSetup::Build()
{
	Context = NewObject<UInputMappingContext>(this, TEXT("IMC_Ikki"));

	Steer = MakeAction(TEXT("IA_Steer"), EInputActionValueType::Axis2D);
	Fast = MakeAction(TEXT("IA_Fast"), EInputActionValueType::Boolean);
	Slow = MakeAction(TEXT("IA_Slow"), EInputActionValueType::Boolean);
	StrafeLeft = MakeAction(TEXT("IA_StrafeLeft"), EInputActionValueType::Boolean);
	StrafeRight = MakeAction(TEXT("IA_StrafeRight"), EInputActionValueType::Boolean);
	Boost = MakeAction(TEXT("IA_Boost"), EInputActionValueType::Boolean);
	ToggleHorizon = MakeAction(TEXT("IA_ToggleHorizon"), EInputActionValueType::Boolean);
	Relevel = MakeAction(TEXT("IA_Relevel"), EInputActionValueType::Boolean);
	Zoom = MakeAction(TEXT("IA_Zoom"), EInputActionValueType::Axis1D);
	Lock = MakeAction(TEXT("IA_Lock"), EInputActionValueType::Boolean);
	Fire = MakeAction(TEXT("IA_Fire"), EInputActionValueType::Boolean);
	Missile = MakeAction(TEXT("IA_Missile"), EInputActionValueType::Boolean);
	Quit = MakeAction(TEXT("IA_Quit"), EInputActionValueType::Boolean);

	// Les touches lettres suivent la disposition du clavier : EKeys::Z est la touche Z en AZERTY.
	Context->MapKey(Steer, EKeys::Mouse2D);
	Context->MapKey(Fast, EKeys::Z);
	Context->MapKey(Slow, EKeys::S);
	Context->MapKey(StrafeLeft, EKeys::Q);
	Context->MapKey(StrafeRight, EKeys::D);
	Context->MapKey(Boost, EKeys::SpaceBar);
	Context->MapKey(ToggleHorizon, EKeys::X);
	Context->MapKey(Relevel, EKeys::R);
	Context->MapKey(Zoom, EKeys::MouseWheelAxis);
	Context->MapKey(Lock, EKeys::LeftShift);
	Context->MapKey(Fire, EKeys::LeftMouseButton);
	Context->MapKey(Missile, EKeys::RightMouseButton);
	Context->MapKey(Quit, EKeys::Escape);
}
