#include "UI/Kit/IkkiIconLibrary.h"

#include "Brushes/SlateImageBrush.h"
#include "Core/IkkiCsv.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

namespace
{
	struct FIkkiLoadedIcon
	{
		UTexture2D* Texture = nullptr;
		TSharedPtr<FSlateBrush> Brush;
	};

	/** Icônes déjà cherchées (une image absente est notée aussi, pour ne pas la relire). */
	TMap<FName, FIkkiLoadedIcon>& GetLoadedIcons()
	{
		static TMap<FName, FIkkiLoadedIcon> Loaded;
		return Loaded;
	}

	const FIkkiLoadedIcon* LoadIkkiIcon(FName IconName)
	{
		if (IconName.IsNone())
		{
			return nullptr;
		}
		TMap<FName, FIkkiLoadedIcon>& Loaded = GetLoadedIcons();
		if (const FIkkiLoadedIcon* Found = Loaded.Find(IconName))
		{
			return Found->Texture ? Found : nullptr;
		}
		FIkkiLoadedIcon& Icon = Loaded.Add(IconName);
		const FString File = IkkiCsv::GetDataPath(FString::Printf(TEXT("Icones/%s.png"), *IconName.ToString().ToLower()));
		if (!FPaths::FileExists(File))
		{
			return nullptr;
		}
		Icon.Texture = FImageUtils::ImportFileAsTexture2D(File);
		if (!Icon.Texture)
		{
			return nullptr;
		}
		Icon.Texture->AddToRoot(); // Gardée pour toute la partie.
		Icon.Brush = MakeShared<FSlateImageBrush>(Icon.Texture, FVector2D(Icon.Texture->GetSizeX(), Icon.Texture->GetSizeY()));
		return &Icon;
	}
}

const FSlateBrush* IkkiIconLibrary::FindBrush(FName IconName)
{
	const FIkkiLoadedIcon* Icon = LoadIkkiIcon(IconName);
	return Icon ? Icon->Brush.Get() : nullptr;
}

UTexture2D* IkkiIconLibrary::FindTexture(FName IconName)
{
	const FIkkiLoadedIcon* Icon = LoadIkkiIcon(IconName);
	return Icon ? Icon->Texture : nullptr;
}
