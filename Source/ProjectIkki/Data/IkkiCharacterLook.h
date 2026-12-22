#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "IkkiCharacterLook.generated.h"

class UAnimInstance;
class USkeletalMesh;

/**
 * Modèle 3D du personnage de la ville, choisi dans Config/DefaultGame.ini (section IkkiCharacterLook) :
 * pour en changer, il suffit d'y écrire d'autres chemins, sans recompiler. Le modèle regarde vers +Y et a l'origine
 * aux pieds, comme tous les personnages d'Unreal. Modèle absent : le personnage garde sa silhouette en formes simples.
 */
UCLASS(Config = Game, DefaultConfig)
class PROJECTIKKI_API UIkkiCharacterLook : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, Category = "Personnage")
	TSoftObjectPtr<USkeletalMesh> Mesh;

	/** Animation Blueprint, fait pour le même squelette que le modèle. */
	UPROPERTY(Config, EditAnywhere, Category = "Personnage")
	TSoftClassPtr<UAnimInstance> Animation;
};
