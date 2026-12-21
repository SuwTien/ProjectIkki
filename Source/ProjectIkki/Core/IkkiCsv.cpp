#include "Core/IkkiCsv.h"

#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogIkkiCsv, Log, All);

namespace
{
	TArray<FString> SplitCsvLine(const FString& Line, TCHAR Separator)
	{
		// Découpe simple, avec les guillemets d'Excel (« "texte; avec séparateur" »).
		TArray<FString> Fields;
		FString Current;
		bool bQuoted = false;
		for (int32 Index = 0; Index < Line.Len(); ++Index)
		{
			const TCHAR Char = Line[Index];
			if (Char == TEXT('"'))
			{
				if (bQuoted && Index + 1 < Line.Len() && Line[Index + 1] == TEXT('"'))
				{
					Current.AppendChar(TEXT('"'));
					++Index;
				}
				else
				{
					bQuoted = !bQuoted;
				}
			}
			else if (Char == Separator && !bQuoted)
			{
				Fields.Add(Current.TrimStartAndEnd());
				Current.Reset();
			}
			else
			{
				Current.AppendChar(Char);
			}
		}
		Fields.Add(Current.TrimStartAndEnd());
		return Fields;
	}
}

FString IkkiCsv::GetDataPath(const FString& RelativePath)
{
	return FPaths::ProjectDir() / TEXT("Data") / RelativePath;
}

bool IkkiCsv::ReadRows(const FString& Path, TArray<TArray<FString>>& OutRows)
{
	OutRows.Reset();
	FString Content;
	if (!FFileHelper::LoadFileToString(Content, *Path))
	{
		UE_LOG(LogIkkiCsv, Warning, TEXT("Fichier introuvable : %s"), *Path);
		return false;
	}

	TArray<FString> Lines;
	Content.ParseIntoArrayLines(Lines);
	if (Lines.Num() == 0)
	{
		return true;
	}
	const TCHAR Separator = Lines[0].Contains(TEXT(";")) ? TEXT(';') : TEXT(',');
	for (int32 LineIndex = 1; LineIndex < Lines.Num(); ++LineIndex)
	{
		OutRows.Add(SplitCsvLine(Lines[LineIndex], Separator));
	}
	return true;
}

float IkkiCsv::ParseFloat(const FString& Field)
{
	return FCString::Atof(*Field.Replace(TEXT(","), TEXT(".")));
}
