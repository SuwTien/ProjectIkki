#include "Flight/IkkiEngineSoundComponent.h"

#include "Combat/IkkiHealthComponent.h"
#include "Core/IkkiNetLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Flight/IkkiBoostComponent.h"
#include "Flight/IkkiFlightComponent.h"
#include "GameFramework/Actor.h"

UIkkiEngineSoundComponent::UIkkiEngineSoundComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UIkkiEngineSoundComponent::BeginPlay()
{
	Super::BeginPlay();
	Flight = GetOwner()->FindComponentByClass<UIkkiFlightComponent>();
	Boost = GetOwner()->FindComponentByClass<UIkkiBoostComponent>();
	Health = GetOwner()->FindComponentByClass<UIkkiHealthComponent>();
}

void UIkkiEngineSoundComponent::CreateSounds()
{
	bCreated = true;
	const UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	if (const UIkkiSoundCatalog* Catalog = GameInstance ? GameInstance->GetSubsystem<UIkkiSoundCatalog>() : nullptr)
	{
		Engine = Catalog->Create(*GetOwner(), TEXT("REACTEUR"), true);
		BoostBurst = Catalog->Create(*GetOwner(), TEXT("BOOST_COUP"), false);
		BoostHold = Catalog->Create(*GetOwner(), TEXT("BOOST_TENU"), true);
	}
}

float UIkkiEngineSoundComponent::GetRegime() const
{
	const FIkkiFlightSettings& Speeds = Flight->Settings;
	const float Offset = FMath::Abs(Flight->GetSpeed()) - Speeds.NormalSpeed;
	const float Range = Offset >= 0.f ? Speeds.FastSpeed - Speeds.NormalSpeed : Speeds.NormalSpeed - Speeds.SlowSpeed;
	return FMath::Clamp(Offset / FMath::Max(Range, 1.f), -1.f, 1.f);
}

void UIkkiEngineSoundComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// L'avion n'est reconnu comme le sien qu'une fois pris par le joueur, parfois après BeginPlay (en ligne).
	if (!Flight.IsValid() || !Boost.IsValid() || !IkkiNet::IsLocallySimulated(GetOwner()))
	{
		return;
	}
	if (!bCreated)
	{
		CreateSounds();
	}

	const bool bAlive = !Health.IsValid() || !Health->IsDead();
	const bool bBoosting = bAlive && Boost->IsBoosting();
	if (bBoosting && !bWasBoosting)
	{
		BoostBurst.Restart();
	}
	bWasBoosting = bBoosting;

	EngineLevel = FMath::FInterpConstantTo(EngineLevel, bAlive ? 1.f : 0.f, DeltaTime, 1.f / Settings.EngineFade);
	BoostLevel = FMath::FInterpConstantTo(BoostLevel, bBoosting ? 1.f : 0.f, DeltaTime, 1.f / (bBoosting ? Settings.BoostFadeIn : Settings.BoostFadeOut));

	const float Regime = GetRegime();
	Engine.SetPitch(1.f + Settings.PitchChange * Regime);
	Engine.SetVolume(EngineLevel * (1.f + Settings.VolumeChange * Regime));
	BoostHold.SetVolume(BoostLevel);
}
