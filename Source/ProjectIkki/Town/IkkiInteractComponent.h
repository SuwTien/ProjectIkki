#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IkkiInteractComponent.generated.h"

class AIkkiShopStand;

/**
 * Sur le personnage du joueur : trouve la boutique devant laquelle il regarde, même d'un peu loin.
 * Seul le cap de la caméra compte : regarder vers le sol ou vers le ciel ne gêne pas.
 */
UCLASS(ClassGroup = (Ikki))
class PROJECTIKKI_API UIkkiInteractComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiInteractComponent();

	/** Distance maximale entre le personnage et la boutique, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	float Range = 2000.f;

	/** Boutique visée et à portée, ou nullptr. */
	const AIkkiShopStand* GetAimedShop() const { return AimedShop.Get(); }

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	const AIkkiShopStand* FindAimedShop() const;

	TWeakObjectPtr<const AIkkiShopStand> AimedShop;
};
