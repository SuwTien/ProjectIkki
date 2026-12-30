#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/IkkiSkillDefinition.h"
#include "Data/IkkiStatDefinition.h"
#include "IkkiSkillComponent.generated.h"

class UGameInstance;

/** Ce que les points placés et les buffs en cours changent sur l'avion. Sans rien (ou sans ce composant, un mob) : neutre. */
struct FIkkiBuffStats
{
	/** Multiplie les dégâts du canon et des missiles. */
	float DamageFactor = 1.f;
	/** Multiplie les dégâts reçus. */
	float DamageTakenFactor = 1.f;
	/** Chances (0..1) qu'un tir ennemi rate. */
	float EvasionChance = 0.f;
	/** Salves de missiles par tir (Frénésie : 2 = tac, tac). */
	int32 MissilesPerShot = 1;
	/** Multiplie le temps entre deux balles du canon (Rafale) : 0,5 = deux fois plus vite. S'ajoute au réact de l'arme, hors de son plafond. */
	float CannonIntervalFactor = 1.f;
	/** Attaque en plus pour les missiles seulement, en %. */
	float MissileAttack = 0.f;
	/** Précision en plus des buffs, en % : s'ajoute à celle de l'arme (qui a déjà celle de l'avion et du pilote). */
	float Precision = 0.f;
	/** Pénétration, en % : se retire de la défense de la cible (UIkkiHealthComponent::ApplyDamage). */
	float Pierce = 0.f;

	/** Dégâts d'une munition : l'attaque de l'arme (en %) s'ajoute à celle de l'avion. */
	float GetDamage(float WeaponDamage, float WeaponAttackBonus) const { return WeaponDamage * (DamageFactor + WeaponAttackBonus / 100.f); }
};

/** Un buff en cours, recopié à tous (effets et HUD). */
USTRUCT()
struct FIkkiActiveBuff
{
	GENERATED_BODY()

	UPROPERTY()
	FName SkillId;

	/** Compétence lancée par le joueur (le groupe, s'il vient d'un groupe ; sinon la même). */
	UPROPERTY()
	FName SourceId;

	UPROPERTY()
	uint8 Effect = 0;

	UPROPERTY()
	float Power = 0.f;

	/** Voir FIkkiSkillDefinition::MissileAttack. */
	UPROPERTY()
	float MissileAttack = 0.f;

	/** Précision et pénétration en plus, en %. */
	UPROPERTY()
	float Precision = 0.f;

	UPROPERTY()
	float Pierce = 0.f;

	/** Heure du serveur où il s'arrête. */
	UPROPERTY()
	float EndTime = 0.f;
};

/** Une compétence en recharge, recopiée au pilote (HUD). */
USTRUCT()
struct FIkkiSkillCooldown
{
	GENERATED_BODY()

	UPROPERTY()
	FName SkillId;

	/** Heure du serveur où elle est de nouveau prête. */
	UPROPERTY()
	float ReadyTime = 0.f;

	UPROPERTY()
	float Duration = 0.f;
};

/**
 * Compétences de l'avion : le pilote appuie sur une touche de la barre (1 à 0), le serveur vérifie
 * (compétence de sa classe, rechargée, avion en vie) puis lance la brique : réparation tout de suite,
 * ou buff pour quelques secondes, sur soi ou sur le joueur choisi (UIkkiSkillTargetingComponent). Les buffs sont recopiés à tous : chaque machine en tire les mêmes
 * effets (GetBuffStats), que le canon, les missiles, la vie et les tirs de mobs consultent.
 */
UCLASS(ClassGroup = (Ikki), meta = (BlueprintSpawnableComponent))
class PROJECTIKKI_API UIkkiSkillComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIkkiSkillComponent();

	/**
	 * Serveur : lance l'effet d'une compétence (ce rang-là), sans barre, recharge ni Flux ; un groupe lance
	 * chacune de ses compétences au rang acheté. Sert à la barre (après ses vérifications) et pourra servir aux objets.
	 */
	void ApplySkill(const FIkkiSkillDefinition& Skill) { Apply(Skill, Skill.Id, *GetOwner()); }

	/** Pilote : compétence de cette case de la barre (0..9), achetée, rechargée, avec assez de Flux ; sinon nullptr. */
	const FIkkiSkillDefinition* FindReadySlotSkill(int32 Index) const;

	/** Compétence au rang acheté, avec les maîtrises du pilote, ou nullptr. */
	const FIkkiSkillDefinition* FindOwnedSkill(FName SkillId) const;

	/** Pilote : demande au serveur de lancer cette compétence sur cet avion (le sien ou un autre). */
	void UseSkill(FName SkillId, AActor* Target);

	/** Vrai si Caster peut viser Target. Même règle pour l'affichage et pour le serveur. */
	static bool CanTarget(const AActor& Caster, const AActor& Target, EIkkiSkillTarget Rule);

	/** Effets des buffs en cours sur cet acteur (valeurs neutres s'il n'a pas de compétences). */
	static FIkkiBuffStats GetBuffStats(const AActor* Actor);

	/** Buffs pas encore finis, pour les fenêtres. */
	TArray<FIkkiActiveBuff> GetRunningBuffs() const;

	/** Ceux de l'avion piloté sur ce PC ; vide à pied, en ville. */
	static TArray<FIkkiActiveBuff> GetLocalRunningBuffs(const UGameInstance& GameInstance);

	/** Seul endroit qui dit ce qu'un buff ajoute à une stat, en %. */
	static float GetBuffBonus(EIkkiSkillEffect Effect, float Power, float Precision, EIkkiStat Stat);

	/** Recharge restante d'une compétence, en s, et sa durée totale (HUD). */
	float GetCooldownLeft(FName SkillId, float& OutDuration) const;

	/** Temps restant du buff de cette compétence, en s (0 s'il n'est pas actif). */
	float GetBuffTimeLeft(FName SkillId) const;

	/** Vrai si cette compétence à activer / désactiver est en marche. */
	bool IsToggledOn(FName SkillId) const;

	/** Bombardement en marche, au rang acheté, ou nullptr : les missiles partent alors normalement. */
	const FIkkiSkillDefinition* FindActiveBombing() const;

	/** Mode tourelle en marche, au rang acheté, ou nullptr. */
	const FIkkiSkillDefinition* FindActiveTurret() const;

	/** Dôme lancé par cet avion et pas encore fini (tourelle de défense), au rang acheté, ou nullptr. Il est alors immobile. */
	const FIkkiSkillDefinition* FindActiveDome() const;

	/** Pareil pour n'importe quel acteur : vrai s'il est immobile sous son dôme. */
	static bool IsDomeOn(const AActor* Actor);

	/** Vrai si Tonneaux infinis est en marche : pas de recharge entre deux tonneaux. */
	bool IsFreeRollOn() const;

	/** Vrai si la marche arrière est en marche : S fait reculer. */
	bool IsReverseOn() const;

	/** Heure du serveur, connue de tous. */
	float GetNetTime() const;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UFUNCTION(Server, Reliable)
	void ServerUseSkill(FName SkillId, AActor* Target);

	/** Serveur : vérifie puis lance. Faux si la compétence est refusée. */
	bool TryUseSkill(FName SkillId, AActor* Target);
	/** Avions qui reçoivent la compétence : la cible choisie, ou toute la formation. Vide = personne à portée. */
	void GatherTargets(EIkkiSkillTarget Rule, AActor* Chosen, TArray<AActor*>& OutTargets) const;
	/** Serveur : lance l'effet sur cet avion, et prévient son pilote si c'est un autre joueur. */
	void LaunchOn(AActor& Target, const FIkkiSkillDefinition& Skill);
	/** Serveur : rend de la vie ou du bouclier à cet avion, avec le bonus de soin de Caster. */
	void ApplyHeal(const FIkkiSkillDefinition& Skill, const AActor& Caster);
	/** Première compétence en marche qui convient, au rang acheté, ou nullptr. */
	const FIkkiSkillDefinition* FindActive(TFunctionRef<bool(const FIkkiSkillDefinition&)> Fits) const;
	/** Vrai si on peut l'arrêter, ou s'il reste au moins une seconde de Flux pour la mettre en marche. */
	bool CanToggle(const FIkkiSkillDefinition& Skill) const;
	/** Serveur : met en marche ou arrête. */
	bool Toggle(const FIkkiSkillDefinition& Skill);
	/** Serveur : Flux des compétences en marche ; à sec, elles s'arrêtent. */
	void DrainToggles(float Seconds);
	/** Effet sur cet avion. Caster = qui lance : les rangs d'un groupe sont les siens. */
	void Apply(const FIkkiSkillDefinition& Skill, FName SourceId, const AActor& Caster, bool bFromGroup = false);
	/** Serveur : arrête le dôme avant sa fin ; sa recharge continue. */
	void StopDome();
	/** Serveur : la défense du dôme, pour les membres de la formation assez proches ; elle s'arrête dès qu'ils s'éloignent. */
	void ShareDome();
	/** Serveur : reçoit la défense du dôme d'un autre avion, jusqu'à la prochaine mise à jour. */
	void ReceiveDome(const FIkkiSkillDefinition& Dome);
	/** Serveur : les mobs proches attaquent cet avion. */
	void TauntMobs(const FIkkiSkillDefinition& Skill);
	void ClearBuffs();
	void HandleDeath(AActor* DeadActor);
	/** Serveur : retire les buffs finis et met à jour ce qui en dépend (bouclier, dégâts reçus). */
	void RefreshBuffs();
	FIkkiBuffStats ComputeStats() const;

	UPROPERTY(Replicated)
	TArray<FIkkiActiveBuff> ActiveBuffs;

	UPROPERTY(Replicated)
	TArray<FIkkiSkillCooldown> Cooldowns;

	float RefreshTime = 0.f;
};
