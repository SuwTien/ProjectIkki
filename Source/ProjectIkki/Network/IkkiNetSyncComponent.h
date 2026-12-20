#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiNetSettings.h"
#include "Network/IkkiNetState.h"
#include "IkkiNetSyncComponent.generated.h"

/**
 * Fait voir les avions des autres joueurs, de façon fluide.
 * - Son propre avion : vole tout de suite sur sa machine (aucune attente du serveur) et envoie son état.
 * - Le serveur relaie cet état aux autres joueurs.
 * - Les autres avions : affichés un peu dans le passé, en glissant entre deux états reçus.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiNetSyncComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiNetSyncComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ikki")
	FIkkiNetSettings Settings;

	/** Partie visuelle de l'avion, qui porte l'inclinaison. */
	void SetVisualRoot(USceneComponent* InVisualRoot);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** Joueur qui pilote vers serveur : pas de garantie d'arrivée, le suivant remplace celui qui se perd. */
	UFUNCTION(Server, Unreliable)
	void ServerReceiveState(const FIkkiNetState& State);

	UFUNCTION()
	void OnRep_ReplicatedState();

	void SendState(float DeltaTime);
	FIkkiNetState CaptureState() const;
	void PushSnapshot(const FIkkiNetState& State);
	void ApplyInterpolated();

	/** Dernier état du pilote, recopié par le serveur vers les autres joueurs (pas vers le pilote). */
	UPROPERTY(ReplicatedUsing = OnRep_ReplicatedState)
	FIkkiNetState ReplicatedState;

	/** États reçus, du plus ancien au plus récent. */
	TArray<FIkkiNetState> Snapshots;

	/** Écart estimé entre notre horloge et celle du pilote, en s. */
	float ClockOffset = 0.f;
	bool bHasClockOffset = false;

	float SendAccumulator = 0.f;
	FVector LastSentLocation = FVector::ZeroVector;
	TWeakObjectPtr<USceneComponent> VisualRoot;
};
