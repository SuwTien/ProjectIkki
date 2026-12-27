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
		Icon.Texture = IkkiIconLibrary::LoadDataTexture(FString::Printf(TEXT("Icones/%s.png"), *IconName.ToString().ToLower()));
		if (!Icon.Texture)
		{
			return nullptr;
		}
		Icon.Brush = MakeShared<FSlateImageBrush>(Icon.Texture, FVector2D(Icon.Texture->GetSizeX(), Icon.Texture->GetSizeY()));
		return &Icon;
	}
}

UTexture2D* IkkiIconLibrary::LoadDataTexture(const FString& RelativePath)
{
	// Le HUD demande ses images à chaque image affichée : une seule lecture du fichier, une seule texture.
	// Une image absente est notée aussi, pour ne pas la rechercher.
	static TMap<FString, UTexture2D*> LoadedTextures;
	if (UTexture2D* const* Found = LoadedTextures.Find(RelativePath))
	{
		return *Found;
	}
	const FString File = IkkiCsv::GetDataPath(RelativePath);
	UTexture2D* Texture = FPaths::FileExists(File) ? FImageUtils::ImportFileAsTexture2D(File) : nullptr;
	LoadedTextures.Add(RelativePath, Texture);
	if (Texture)
	{
		Texture->AddToRoot();
	}
	return Texture;
}

const FSlateBrush* IkkiIconLibrary::FindBrush(FName IconName)
{
	const FIkkiLoadedIcon* Icon = LoadIkkiIcon(IconName);
	return Icon ? Icon->Brush.Get() : nullptr;
}

const FSlateBrush* IkkiIconLibrary::FindLargeBrush(FName IconName)
{
	const FSlateBrush* Large = IconName.IsNone() ? nullptr : FindBrush(FName(*(TEXT("grands/") + IconName.ToString())));
	return Large ? Large : FindBrush(IconName);
}

bool IkkiIconLibrary::IsColored(FName IconName)
{
	return IconName.ToString().StartsWith(TEXT("avion_"));
}

UTexture2D* IkkiIconLibrary::FindTexture(FName IconName)
{
	const FIkkiLoadedIcon* Icon = LoadIkkiIcon(IconName);
	return Icon ? Icon->Texture : nullptr;
}
