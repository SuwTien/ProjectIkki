#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiItemDefinition.h"
#include "Mastery/IkkiMasteryDefinition.h"
#include "Mastery/IkkiMasteryLevel.h"
#include "IkkiMasteryXpComponent.generated.h"

class UIkkiMasteries;
class UIkkiMasteryCatalog;
struct FIkkiShotSource;
struct FIkkiSkillDefinition;

/**
 * Sur l'avion : compte ce que le pilote fait et le change en XP de maîtrise (Data/Maitrises.csv).
 * Serveur : tirs qui touchent, compétences, soins, bouclier. Machine du pilote : boost, tonneaux, marche arrière, qu'elle seule connaît.
 * L'XP est groupée et remise environ une fois par seconde à UIkkiMasteries, sur le PC du pilote. Un niveau gagné
 * renvoie l'équipement au serveur (UIkkiLoadoutComponent) et s'affiche au HUD.
 * Rien n'est donné sur le moment : l'équipement ne change donc jamais au milieu d'un tir ou d'une compétence.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiMasteryXpComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiMasteryXpComponent();

	/** Serveur : une balle de Shooter touche Victim. À appeler avant les dégâts : une cible déjà abattue ne rapporte rien. */
	static void ReportCannonHit(const AActor* Shooter, const AActor& Victim);

	/** Serveur : pareil pour un missile ou une bombe. */
	static void ReportMissileHit(const AActor* Shooter, const AActor& Victim, const FIkkiShotSource& Shot);

	/** Serveur : compétence lancée ; un groupe compte pour chacune de ses compétences. */
	void ReportSkillUse(const FIkkiSkillDefinition& Skill);

	/** Serveur : vie ou bouclier vraiment rendu par un soin de cet avion. */
	void ReportHeal(FName SkillId, float Points);

	/** Pilote : un tonneau a fait rater un missile. */
	void ReportDodge();

	/** Niveaux gagnés à l'instant (« Boost Lv5 »), pendant quelques secondes ; vide sinon. */
	FString GetRecentMessage() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** Tireur qui gagne quelque chose à toucher Victim (un ennemi en vie), et met les deux en combat ; sinon nullptr. */
	static UIkkiMasteryXpComponent* FindForHit(const AActor* Shooter, const AActor& Victim);

	void HandleShieldAbsorbed(float Points);
	void HandleLevelGained(FName Id, int32 NewLevel);

	UFUNCTION(Client, Reliable)
	void ClientReceiveXp(const TArray<FIkkiMasteryGain>& Gains);

	const UIkkiMasteryCatalog& GetCatalog() const;
	UIkkiMasteries* GetMasteries() const;
	/** Maîtrise de l'arme montée, ou nullptr. */
	const FIkkiMasteryDefinition* FindWeaponMastery(EIkkiItemType WeaponType) const;
	/** Units : balles, secondes, points… selon la source. Sans effet si Mastery est nullptr. */
	void Add(const FIkkiMasteryDefinition* Mastery, float Units);
	/** Seulement si cette compétence monte avec cette source. */
	void AddForSkill(FName SkillId, EIkkiMasterySource Source, float Units);
	/** Pilote : boost et marche arrière en cours. */
	void CountFlight(float DeltaTime);
	/** Remet l'XP en attente au pilote. */
	void Flush();
	void GiveToPilot(const TArray<FIkkiMasteryGain>& Gains);

	/** XP pas encore remise. */
	TArray<FIkkiMasteryGain> Pending;
	/** Serveur : dernières salves de bombardement déjà comptées. */
	TArray<uint8> CountedSalvos;

	FString Message;
	double MessageTime = -100.0;
	/** Un niveau gagné pas encore envoyé au serveur. */
	bool bLevelsToSend = false;
	float TimeToFlush = 0.f;
	float TimeToSave = 0.f;
	FDelegateHandle LevelGainedHandle;
};
