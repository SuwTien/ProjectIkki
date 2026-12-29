#include "Flight/IkkiEngineFlameComponent.h"

#include "Core/IkkiVisualLibrary.h"
#include "Flight/IkkiBoostComponent.h"
#include "Flight/IkkiFlightComponent.h"
#include "Flight/IkkiHullComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	/** Matériau lumineux fait par Outils/Avions/materiau_flamme.py. */
	const TCHAR* EngineFlameMaterialPath = TEXT("/Game/Effets/M_Flamme.M_Flamme");
	const FName EngineFlameColorParameter(TEXT("Color"));
	/** Le cône du moteur fait 100 cm de haut et de large. */
	constexpr float EngineFlameMeshSize = 100.f;
}

UIkkiEngineFlameComponent::UIkkiEngineFlameComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCastShadow(false);
	SetStaticMesh(UIkkiVisualLibrary::GetBasicShape(TEXT("Cone")));
}

void UIkkiEngineFlameComponent::BeginPlay()
{
	Super::BeginPlay();
	Flight = GetOwner()->FindComponentByClass<UIkkiFlightComponent>();
	Boost = GetOwner()->FindComponentByClass<UIkkiBoostComponent>();
	Hull = Cast<UIkkiHullComponent>(GetAttachParent());
	Length = Flight.IsValid() ? Settings.IdleLength : Settings.MobLength;
	LastLocation = GetComponentLocation();
	if (Hull.IsValid())
	{
		Hull->OnHullChanged.AddUObject(this, &UIkkiEngineFlameComponent::Rebuild);
		Rebuild();
	}
}

void UIkkiEngineFlameComponent::Rebuild()
{
	ClearInstances();
	Nozzles.Reset();
	if (const FIkkiHullDefinition* Definition = Hull->GetShownDefinition())
	{
		Nozzles = Definition->Nozzles;
	}
	for (const FIkkiEngineNozzle& Nozzle : Nozzles)
	{
		AddInstance(FTransform::Identity);
	}
	if (Nozzles.Num() > 0)
	{
		if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, EngineFlameMaterialPath))
		{
			SetMaterial(0, Base);
			CreateDynamicMaterialInstance(0)->SetVectorParameterValue(EngineFlameColorParameter, Nozzles[0].Color);
		}
		ApplyLength();
	}
	SetComponentTickEnabled(Flight.IsValid() && Nozzles.Num() > 0);
}

float UIkkiEngineFlameComponent::GetWantedLength(float ForwardSpeed) const
{
	const float Fast = FMath::Max(1.f, Flight->Settings.FastSpeed);
	if (ForwardSpeed <= Fast || !Boost.IsValid())
	{
		return FMath::Lerp(Settings.IdleLength, Settings.FastLength, FMath::Clamp(ForwardSpeed / Fast, 0.f, 1.f));
	}
	const float BoostRange = FMath::Max(1.f, Boost->Settings.BoostSpeed - Fast);
	return FMath::Lerp(Settings.FastLength, Settings.BoostLength, FMath::Clamp((ForwardSpeed - Fast) / BoostRange, 0.f, 1.f));
}

void UIkkiEngineFlameComponent::ApplyLength()
{
	// Le cône pointe vers le haut : on le couche vers l'arrière (-X), sa base dans le réacteur.
	const FQuat Backward = FRotationMatrix::MakeFromZY(-FVector::ForwardVector, FVector::RightVector).ToQuat();
	for (int32 Index = 0; Index < Nozzles.Num(); ++Index)
	{
		const FIkkiEngineNozzle& Nozzle = Nozzles[Index];
		const float FlameLength = Length * (Nozzle.Width + Nozzle.Height) / 2.f;
		const FVector Center = Nozzle.Location - FVector(FlameLength / 2.f, 0.f, 0.f);
		const FVector Scale = FVector(Nozzle.Height, Nozzle.Width, FlameLength) / EngineFlameMeshSize;
		UpdateInstanceTransform(Index, FTransform(Backward, Center, Scale), false, Index == Nozzles.Num() - 1, true);
	}
}

void UIkkiEngineFlameComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const FVector Location = GetComponentLocation();
	const float ForwardSpeed = FVector::DotProduct(Location - LastLocation, GetForwardVector()) / FMath::Max(DeltaTime, UE_KINDA_SMALL_NUMBER);
	LastLocation = Location;
	if (!Flight.IsValid())
	{
		return;
	}
	Length = FMath::FInterpTo(Length, GetWantedLength(ForwardSpeed), DeltaTime, Settings.Response);
	ApplyLength();
}
