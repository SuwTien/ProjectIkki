#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiCrashSettings.h"
#include "IkkiCrashDamageComponent.generated.h"

struct FHitResult;

/**
 * Sur l'avion : heurter le décor (sol, colonnes...) coûte une part de la vie. La machine du pilote voit le choc (c'est elle qui
 * fait voler l'avion) et l'annonce au serveur, qui retire les points.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiCrashDamageComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiCrashDamageComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiCrashSettings Settings;

protected:
	virtual void BeginPlay() override;

private:
	/** Machine du pilote : l'avion a touché quelque chose. Frontal : 0 = rasant, 1 = de face. */
	void HandleImpact(const FHitResult& Hit, float Frontal);

	UFUNCTION(Server, Reliable)
	void ServerReportCrash();

	/** Machine du pilote : dernier contact franc avec le décor. */
	double LastContactTime = -1000.0;

	/** Serveur : dernier choc compté. */
	double LastCrashTime = -1000.0;
};
