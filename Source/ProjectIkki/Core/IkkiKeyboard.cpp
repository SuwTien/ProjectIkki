#include "Core/IkkiKeyboard.h"

#include "CoreMinimal.h"

#if PLATFORM_WINDOWS
// Déclarée à la main : windows.h apporte des macros gênantes (DrawText...) dans la compilation « unity ».
extern "C" __declspec(dllimport) unsigned int __stdcall MapVirtualKeyW(unsigned int Code, unsigned int MapType);
#endif

FKey IkkiKeyboard::GetKeyLeftOfOne()
{
#if PLATFORM_WINDOWS
	// Numéro physique de la touche, le même sur tous les claviers.
	constexpr uint32 ScanCodeLeftOfOne = 0x29;
	constexpr uint32 ScanCodeToVirtualKey = 1;
	constexpr uint32 VirtualKeyToChar = 2;
	const uint32 VirtualKey = ::MapVirtualKeyW(ScanCodeLeftOfOne, ScanCodeToVirtualKey);
	// Même calcul que le moteur quand la touche est enfoncée (FSlateApplication::OnKeyDown).
	const FKey Key = FInputKeyManager::Get().GetKeyFromCodes(VirtualKey, ::MapVirtualKeyW(VirtualKey, VirtualKeyToChar));
	if (VirtualKey != 0 && Key.IsValid())
	{
		return Key;
	}
#endif
	return EKeys::Tilde;
}
