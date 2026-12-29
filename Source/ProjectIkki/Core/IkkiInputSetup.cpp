#include "Core/IkkiInputSetup.h"

#include "Core/IkkiKeyboard.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"

UInputAction* UIkkiInputSetup::MakeAction(const TCHAR* Name, EInputActionValueType ValueType)
{
	UInputAction* Action = NewObject<UInputAction>(this, Name);
	Action->ValueType = ValueType;
	return Action;
}

namespace
{
	/** Une touche : action, nom, type, touche, et ce qu'affiche l'onglet « Touches » des réglages. */
	struct FIkkiKeyRow
	{
		TObjectPtr<UInputAction> UIkkiInputSetup::* Action;
		const TCHAR* Name;
		EInputActionValueType Type;
		FKey Key;
		const TCHAR* Label;
	};

	/** Seule liste des touches du jeu. Les touches lettres suivent la disposition du clavier (EKeys::Z = Z en AZERTY). */
	const TArray<FIkkiKeyRow>& GetKeyRows()
	{
		static const TArray<FIkkiKeyRow> Rows = {
			{ &UIkkiInputSetup::Steer, TEXT("IA_Steer"), EInputActionValueType::Axis2D, EKeys::Mouse2D, TEXT("Diriger l'avion") },
			{ &UIkkiInputSetup::Fast, TEXT("IA_Fast"), EInputActionValueType::Boolean, EKeys::Z, TEXT("Vitesse rapide") },
			{ &UIkkiInputSetup::Slow, TEXT("IA_Slow"), EInputActionValueType::Boolean, EKeys::S, TEXT("Vitesse lente") },
			{ &UIkkiInputSetup::StrafeLeft, TEXT("IA_StrafeLeft"), EInputActionValueType::Boolean, EKeys::Q, TEXT("Glisser \u00E0 gauche (double appui : tonneau)") },
			{ &UIkkiInputSetup::StrafeRight, TEXT("IA_StrafeRight"), EInputActionValueType::Boolean, EKeys::D, TEXT("Glisser \u00E0 droite (double appui : tonneau)") },
			{ &UIkkiInputSetup::Boost, TEXT("IA_Boost"), EInputActionValueType::Boolean, EKeys::SpaceBar, TEXT("Boost") },
			{ &UIkkiInputSetup::Land, TEXT("IA_Land"), EInputActionValueType::Boolean, EKeys::C, TEXT("Se poser (pad, ou partout en Tank), d\u00E9coller") },
			{ &UIkkiInputSetup::ToggleHorizon, TEXT("IA_ToggleHorizon"), EInputActionValueType::Boolean, EKeys::X, TEXT("Horizon auto / mode libre") },
			{ &UIkkiInputSetup::Relevel, TEXT("IA_Relevel"), EInputActionValueType::Boolean, EKeys::R, TEXT("Vue arri\u00E8re, remise \u00E0 plat") },
			{ &UIkkiInputSetup::Zoom, TEXT("IA_Zoom"), EInputActionValueType::Axis1D, EKeys::MouseWheelAxis, TEXT("Zoom (pendant la vue arri\u00E8re)") },
			{ &UIkkiInputSetup::Lock, TEXT("IA_Lock"), EInputActionValueType::Boolean, EKeys::LeftShift, TEXT("Cibler, ou courir en ville (maintenir)") },
			{ &UIkkiInputSetup::Fire, TEXT("IA_Fire"), EInputActionValueType::Boolean, EKeys::LeftMouseButton, TEXT("Canon") },
			{ &UIkkiInputSetup::Missile, TEXT("IA_Missile"), EInputActionValueType::Boolean, EKeys::RightMouseButton, TEXT("Missile") },
			{ &UIkkiInputSetup::Inventory, TEXT("IA_Inventory"), EInputActionValueType::Boolean, EKeys::I, TEXT("Inventaire") },
			{ &UIkkiInputSetup::SkillWindow, TEXT("IA_SkillWindow"), EInputActionValueType::Boolean, EKeys::K, TEXT("Comp\u00E9tences") },
			{ &UIkkiInputSetup::Formation, TEXT("IA_Formation"), EInputActionValueType::Boolean, EKeys::F, TEXT("Formation") },
			{ &UIkkiInputSetup::FormationFlight, TEXT("IA_FormationFlight"), EInputActionValueType::Boolean, EKeys::G, TEXT("S'accrocher au chef de la formation, ou se d\u00E9crocher") },
			{ &UIkkiInputSetup::Interact, TEXT("IA_Interact"), EInputActionValueType::Boolean, EKeys::E, TEXT("Ouvrir une boutique en ville (ou clic gauche), ravitailler sur un pad") },
			{ &UIkkiInputSetup::Menu, TEXT("IA_Menu"), EInputActionValueType::Boolean, EKeys::Escape, TEXT("Menu, ou fermer la fen\u00EAtre") },
		};
		return Rows;
	}
}

void UIkkiInputSetup::GetKeyHelp(TArray<TPair<FText, FText>>& OutRows)
{
	for (const FIkkiKeyRow& Row : GetKeyRows())
	{
		OutRows.Emplace(FText::FromString(Row.Label), Row.Key.GetDisplayName());
	}
	OutRows.Emplace(FText::FromString(TEXT("Barre de comp\u00E9tences")), FText::FromString(TEXT("1 \u00E0 0")));
}

void UIkkiInputSetup::Build()
{
	Context = NewObject<UInputMappingContext>(this, TEXT("IMC_Ikki"));
	for (const FIkkiKeyRow& Row : GetKeyRows())
	{
		UInputAction* Action = MakeAction(Row.Name, Row.Type);
		this->*Row.Action = Action;
		Context->MapKey(Action, Row.Key);
	}

	// Hors de GetKeyRows : cette touche ne doit pas apparaître dans l'onglet « Touches » (Ced).
	SelfCast = MakeAction(TEXT("IA_SelfCast"), EInputActionValueType::Boolean);
	Context->MapKey(SelfCast, IkkiKeyboard::GetKeyLeftOfOne());

	// Barre de compétences : rangée du haut du clavier, 1 à 9 puis 0 pour la dixième case.
	// En AZERTY, Unreal voit ces touches sans Maj comme & é " ' ( - è _ ç à : on écoute les deux.
	static const FKey SkillKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five,
		EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine, EKeys::Zero };
	static const FKey SkillKeysAzerty[] = { EKeys::Ampersand, EKeys::E_AccentAigu, EKeys::Quote, EKeys::Apostrophe, EKeys::LeftParantheses,
		EKeys::Hyphen, EKeys::E_AccentGrave, EKeys::Underscore, EKeys::C_Cedille, EKeys::A_AccentGrave };
	static_assert(UE_ARRAY_COUNT(SkillKeys) == UE_ARRAY_COUNT(SkillKeysAzerty), "Une touche AZERTY par case");
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(SkillKeys); ++Index)
	{
		UInputAction* Action = MakeAction(*FString::Printf(TEXT("IA_Skill%d"), Index + 1), EInputActionValueType::Boolean);
		SkillSlots.Add(Action);
		Context->MapKey(Action, SkillKeys[Index]);
		Context->MapKey(Action, SkillKeysAzerty[Index]);
	}
}
