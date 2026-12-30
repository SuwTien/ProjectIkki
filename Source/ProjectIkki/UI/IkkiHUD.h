#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "UI/Hud/IkkiHitFeedback.h"
#include "IkkiHUD.generated.h"

class APawn;
class AIkkiPlayerState;
class AIkkiRaceCourse;
class UIkkiFlightComponent;
class UIkkiSkillTargetingComponent;

/**
 * HUD dessiné sur le Canvas (CONCEPTION.md, section 4) :
 * - curseur de la souris, qui va dans tout l'écran, et grand cercle : l'avion y tourne de plus en plus vite, au maximum dès le bord ;
 * - cercle de visée au centre de l'écran, rouge quand une cible à portée est dedans ;
 * - carré sur les cibles dans le grand cercle, flèche au bord pour les autres ;
 * - gros triangle rouge et vie sur la cible ciblée (Maj) ; traînées du canon ;
 * - panneaux au style Hologramme : cadran de l'avion, lieu et crédits, vitesse et recharges ;
 * - course : chrono en haut, flèche verte vers le prochain anneau.
 * Réparti en plusieurs fichiers : IkkiHUD.cpp (cercles, cibles), IkkiHUDStatus.cpp (panneaux du vol), IkkiHUDVitals.cpp (cadran, coups reçus),
 * IkkiHUDMessages.cpp (butin, expérience, avion abattu), IkkiHUDRace.cpp (course),
 * IkkiHUDShapes.cpp (formes de base, traînées), IkkiHUDSkills.cpp (compétences), IkkiHUDTown.cpp (ville),
 * IkkiHUDAreas.cpp (dômes), IkkiHUDFormation.cpp (formation), IkkiHUDNames.cpp (noms des joueurs et des mobs).
 * Textes, verres et jauges sont dessinés par FIkkiHudPaint, le même pour tous ces fichiers.
 * Ne calcule pas la visée lui-même : il lit UIkkiAimComponent.
 */
UCLASS()
class PROJECTIKKI_API AIkkiHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	/** Joueur dont la bulle ou l'avion est sous ce point de l'écran, pendant le choix d'une cible ; sinon nullptr. */
	const AIkkiPlayerState* FindPlayerAt(const FVector2D& ScreenPosition) const;

	/** Point de l'écran d'une position du curseur de pilotage (1 = bord du grand cercle, Y positif vers le haut). */
	FVector2D SteerToScreen(const FVector2D& Cursor) const { return ScreenCenter + FVector2D(Cursor.X, -Cursor.Y) * SteerRadius; }

	/** Bord de l'écran, dans la même unité, depuis le centre. */
	FVector2D GetPointerLimit() const { return ScreenCenter / FMath::Max(SteerRadius, 1.f); }

private:
	/** En ville : pas de viseur, seulement les touches et le nom des portails et des boutiques. */
	void DrawTown(const APawn& ViewedPawn);
	/** Vote du groupe pour un voyage : attente ou résultat, en ville comme en vol. */
	void DrawWarpMessage();
	void DrawShopNames(const APawn& ViewedPawn);
	/** Texte centré au-dessus d'un point du monde, s'il est devant la caméra. */
	void DrawWorldLabel(const FString& Text, const FVector& WorldLocation, const FLinearColor& Color, float Size);
	/** Nom (et niveau) au-dessus des autres joueurs et des mobs, en ville comme en vol (UIkkiNameTagComponent). */
	void DrawNameTags(const APawn& ViewedPawn);
	/** Bottom : milieu du bas du texte. Size : taille des lettres pour un écran de 1080 lignes. */
	void DrawNameTag(const FString& Text, const FVector2D& Bottom, const FLinearColor& Color, float Size);
	/** Curseur de la souris : blanc, ou vert quand une compétence attend sa cible. */
	void DrawPointer(const UIkkiFlightComponent& Flight);
	void DrawAimCircle(const APawn& ViewedPawn);
	/** Mode tourelle : où pointe le canon tant qu'il n'a pas rejoint le viseur. */
	void DrawTurretCannon(const APawn& ViewedPawn);
	void DrawTargetMarkers(const APawn& ViewedPawn);
	void DrawLockedMarker(const FVector2D& OnScreen, const AActor& TargetActor);
	void DrawTracers(const APawn& ViewedPawn);
	void DrawMissileTrails();
	/** Dômes des tourelles de défense : la sphère de leur portée. */
	void DrawDomes();
	void DrawWorldLine(const FVector& Start, const FVector& End, const FLinearColor& Color, float Thickness);
	void DrawFlightPanels(const APawn& ViewedPawn, const UIkkiFlightComponent& Flight);
	/** En haut à droite : nom du lieu et crédits, en ville comme en vol. */
	void DrawPlacePanel(const FString& PlaceName);
	/** Cadran en haut à gauche : vie, bouclier, Flux, classe. */
	void DrawVitals(const APawn& ViewedPawn);
	/** Au milieu en bas, au-dessus des compétences. */
	void DrawBoost(const APawn& ViewedPawn);
	/** Coup reçu : bords de l'écran et points perdus. */
	void DrawHitFeedback();
	/** En bas à droite : vitesse, altitude, gaz, recharges du missile et du tonneau. */
	void DrawSpeedPanel(const APawn& ViewedPawn, const UIkkiFlightComponent& Flight);
	/** Au-dessus de la vitesse : horizon automatique, mode libre ou accroché au chef. */
	void DrawFlightMode(const APawn& ViewedPawn);
	void DrawFlightMessages(const APawn& ViewedPawn);
	/** Les autres membres de la formation du joueur (en ville et en vol). */
	void DrawFormation();
	/** Pendant le choix d'une cible : consigne, cercle autour des avions qu'on peut viser (le sien compris). */
	void DrawSkillTargets(const UIkkiSkillTargetingComponent& Targeting);
	const UIkkiSkillTargetingComponent* GetActiveTargeting() const;
	/** Bulle d'un membre : nom, vie, bouclier. Retourne sa hauteur. */
	float DrawFormationCard(const AIkkiPlayerState& Member, bool bLeader, float Top);
	/** Barre de compétences en bas de l'écran : touches, recharges, buffs en cours. */
	void DrawSkillBar(const APawn& ViewedPawn);
	/** À gauche de la barre : buffs en cours qui n'y sont pas (reçus d'un autre joueur), avec leur temps restant. */
	void DrawOtherBuffs(const APawn& ViewedPawn);

	void DrawCircle(const FVector2D& Center, float Radius, const FLinearColor& Color, int32 Segments = 64);
	void DrawCross(const FVector2D& Center, float Size, const FLinearColor& Color);
	void DrawSquare(const FVector2D& Center, float HalfSize, const FLinearColor& Color);
	void DrawArrow(const FVector2D& Tip, const FVector2D& Direction, float Size, const FLinearColor& Color);

	void DrawRaceMarker();
	AIkkiRaceCourse* FindRaceCourse() const;

	/** Position à l'écran d'un point du monde, s'il est devant la caméra. */
	bool ProjectIfInFront(const FVector& WorldLocation, FVector2D& OutScreen);

	/** Flèche au bord du grand cercle, dans la direction d'un point du monde. */
	void DrawEdgeArrow(const FVector& WorldLocation, float Size, const FLinearColor& Color);

	/** Rayon à l'écran d'un cône de demi-angle donné autour du centre de la vue. */
	float AngleToScreenRadius(float HalfAngleDegrees) const;

	/** Zones cliquables de cette image (choix d'une cible). */
	TArray<TPair<FBox2D, TWeakObjectPtr<const AIkkiPlayerState>>> ClickablePlayers;

	FIkkiHitFeedback HitFeedback;

	FVector2D ScreenCenter = FVector2D::ZeroVector;
	float SteerRadius = 0.f;

	/** Part de la hauteur de l'écran occupée par le grand cercle (diamètre). */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float SteerCircleHeightFraction = 0.8f;

	/** Curseur de la souris, en pixels. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float PointerRadius = 9.f;

	/** Au-delà de cette distance (cm), pas de carré ni de flèche (sauf cible verrouillée ou qui nous vise) : 200 mobs par zone. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float MarkerRange = 200000.f;

	/** Au-delà de MarkerRange et jusqu'à cette distance (cm) : un petit point gris. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float DotRange = 700000.f;

	/** En deçà de MarkerRange, le petit point reste aussi sous le carré jusqu'à cette distance (cm), où le mob devient visible. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float NearDotRange = 30000.f;

	/** En ville : distance jusqu'à laquelle on lit le nom des boutiques (cm). */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float ShopNameRange = 6000.f;

	/** Taille du petit point d'un mob, en pixels : à peine visible (Ced). */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float MobDotSize = 1.f;

	/** Taille du point d'un joueur, en pixels. */
	UPROPERTY(EditAnywhere, Category = "Ikki")
	float FarDotSize = 3.f;
};
