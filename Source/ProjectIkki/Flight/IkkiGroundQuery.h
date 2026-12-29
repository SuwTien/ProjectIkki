#pragma once

#include "CoreMinimal.h"

class AActor;
struct FHitResult;

/** Questions sur le décor solide, partagées par l'atterrissage et le Tank au sol. L'acteur lui-même et les autres avions sont ignorés. */
namespace IkkiGroundQuery
{
	/** Première surface sous From, jusqu'à Depth plus bas. */
	PROJECTIKKI_API bool FindSurface(const AActor& Actor, const FVector& From, float Depth, FHitResult& OutHit);

	/** Vrai si une sphère qui va de From à To heurte le décor. */
	PROJECTIKKI_API bool Sweep(const AActor& Actor, const FVector& From, const FVector& To, float Radius, FHitResult& OutHit);

	/** Vrai si la surface est la mer (AIkkiSea) : elle fait rebondir, mais on ne s'y pose pas et on n'y roule pas. */
	PROJECTIKKI_API bool IsSea(const FHitResult& Surface);

	/** Vrai si la pente est au plus de MaxSlope degrés. */
	PROJECTIKKI_API bool IsWalkable(const FVector& Normal, float MaxSlope);

	/** Hauteur du centre de l'avion posé sur cette surface. Belly : distance du centre au dessous du modèle. */
	PROJECTIKKI_API double GetRestHeight(const FHitResult& Surface, float Belly);

	/** Orientation de l'avion posé : le dos selon la pente, le nez vers ce cap. */
	PROJECTIKKI_API FQuat GetRestRotation(const FVector& Normal, float Yaw);
}
