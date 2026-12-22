#pragma once

#include "CoreMinimal.h"

class UAnimInstance;
class USkeletalMesh;

/**
 * Une apparence de personnage : une ligne de Data/Personnages.csv. Le modèle regarde vers +Y et a l'origine aux pieds,
 * comme tous les personnages d'Unreal ; l'Animation Blueprint est fait pour le même squelette.
 */
struct FIkkiCharacterLook
{
	FName Id;
	FString Name;
	TSoftObjectPtr<USkeletalMesh> Mesh;
	TSoftClassPtr<UAnimInstance> Animation;
};
