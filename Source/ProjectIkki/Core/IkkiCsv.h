#pragma once

#include "CoreMinimal.h"

/**
 * Lecture des listes Excel du jeu (dossier Data/ à la racine du projet), enregistrées en « CSV UTF-8 »,
 * avec « ; » (Excel français) ou « , » (Excel anglais) : le séparateur est lu sur la ligne d'en-tête.
 * Partagé par les objets (Data/Objets) et le butin (Data/Butin.csv).
 */
namespace IkkiCsv
{
	/** Chemin complet d'un fichier de Data/ (« Objets/Canons.csv »). */
	PROJECTIKKI_API FString GetDataPath(const FString& RelativePath);

	/** Lignes du fichier sans l'en-tête, découpées en champs (sans espaces autour). Faux si le fichier manque. */
	PROJECTIKKI_API bool ReadRows(const FString& Path, TArray<TArray<FString>>& OutRows);

	/** Nombre à virgule écrit à la française ou à l'anglaise (« 1,5 » ou « 1.5 »). */
	PROJECTIKKI_API float ParseFloat(const FString& Field);
}
