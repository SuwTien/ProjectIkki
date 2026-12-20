#include "Core/IkkiUserSettings.h"

#include "Kismet/GameplayStatics.h"

namespace
{
	const TCHAR* const SlotName = TEXT("IkkiSettings");
}

UIkkiUserSettings* UIkkiUserSettings::Load()
{
	if (UIkkiUserSettings* Saved = Cast<UIkkiUserSettings>(UGameplayStatics::LoadGameFromSlot(SlotName, 0)))
	{
		return Saved;
	}
	return Cast<UIkkiUserSettings>(UGameplayStatics::CreateSaveGameObject(UIkkiUserSettings::StaticClass()));
}

void UIkkiUserSettings::Save()
{
	MouseSensitivity = FMath::Clamp(MouseSensitivity, MinMouseSensitivity, MaxMouseSensitivity);
	UGameplayStatics::SaveGameToSlot(this, SlotName, 0);
}
