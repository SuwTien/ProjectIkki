#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiNameTagSettings.h"
#include "IkkiNameTagComponent.generated.h"

class AIkkiPlayerState;

/**
 * À poser sur tout ce qui a un nom au-dessus de lui (joueur en ville, avion, mob). Dit seulement quoi écrire :
 * le HUD dessine toutes les étiquettes de la même façon (AIkkiHUD::DrawNameTags). Rien ne passe par le réseau ici :
 * le nom d'un joueur vient de son état (PlayerState), celui d'un mob est recopié par le mob.
 */
UCLASS(ClassGroup = (Ikki))
class PROJECTIKKI_API UIkkiNameTagComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	void SetKind(EIkkiNameTagKind InKind) { Kind = InKind; }
	EIkkiNameTagKind GetKind() const { return Kind; }

	/** Nom fixe (mobs) ; inutile pour un joueur. */
	void SetDisplayName(const FString& InName) { DisplayName = InName; }

	/** 0 = pas de niveau affiché. */
	void SetLevel(int32 InLevel) { Level = InLevel; }
	int32 GetLevel() const { return Level; }

	/** Joueur qui porte cette étiquette, ou nullptr (mob, marchand). */
	const AIkkiPlayerState* GetPlayer() const;

	/** Nom et niveau à écrire ; vide = pas d'étiquette. */
	FString GetText() const;

	/** Étiquettes de tout ce qui est visible dans ce monde. */
	static void GetAll(const UWorld* World, TArray<const UIkkiNameTagComponent*>& OutTags);

private:
	EIkkiNameTagKind Kind = EIkkiNameTagKind::Mob;
	FString DisplayName;
	int32 Level = 0;
};
