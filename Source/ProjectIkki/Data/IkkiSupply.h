#pragma once

#include "CoreMinimal.h"

/** Ce qui s'use en vol et se rachète en ville. L'ordre est celui de la fenêtre et de la sauvegarde. */
enum class EIkkiSupply : uint8 { Health, Shield, Flux, Cannon, Missile };

constexpr int32 IkkiSupplyCount = 5;

/** Réserve de munitions d'une arme. Maximum 0 = pas encore connue : l'arme tire sans compter. */
struct FIkkiAmmo
{
	/** Prend une munition ; faux si la réserve est vide. */
	bool TryUse()
	{
		if (Max <= 0)
		{
			return true;
		}
		if (Count <= 0)
		{
			return false;
		}
		--Count;
		return true;
	}

	/** Change la taille de la réserve en gardant la même part. */
	void SetMax(int32 NewMax)
	{
		const float Ratio = GetRatio();
		Max = FMath::Max(0, NewMax);
		SetRatio(Ratio);
	}

	void SetRatio(float Ratio) { Count = FMath::RoundToInt(FMath::Clamp(Ratio, 0.f, 1.f) * Max); }
	float GetRatio() const { return Max > 0 ? static_cast<float>(Count) / Max : 1.f; }
	int32 GetCount() const { return Count; }
	int32 GetMax() const { return Max; }
	bool IsEmpty() const { return Max > 0 && Count <= 0; }

private:
	int32 Count = 0;
	int32 Max = 0;
};
