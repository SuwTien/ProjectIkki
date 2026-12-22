#include "World/IkkiCharacterPreview.h"

#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"

AIkkiCharacterPreview::AIkkiCharacterPreview()
{
	PrimaryActorTick.bCanEverTick = true;

	// Socle rond de 1,3 m, le dessus sous les pieds.
	Pedestal = UIkkiVisualLibrary::CreateBlock(this, GetCapsuleComponent(), TEXT("Pedestal"), FVector(0.f, 0.f, -HalfHeight - 6.f),
		FVector(1.3f, 1.3f, 0.12f), false);
	Pedestal->SetStaticMesh(UIkkiVisualLibrary::GetBasicShape(TEXT("Cylinder")));

	// Le soleil du décor peut être dans son dos : une lumière douce l'éclaire de face (axe X = vers la caméra).
	FrontLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FrontLight"));
	FrontLight->SetupAttachment(GetCapsuleComponent());
	FrontLight->SetRelativeLocation(FVector(200.f, -120.f, 90.f));
	FrontLight->SetMobility(EComponentMobility::Movable);
	FrontLight->SetIntensityUnits(ELightUnits::Candelas);
	FrontLight->SetIntensity(30.f);
	FrontLight->SetAttenuationRadius(600.f);
	FrontLight->SetCastShadows(false);
}

void AIkkiCharacterPreview::BeginPlay()
{
	Super::BeginPlay();
	UIkkiVisualLibrary::ApplyColor(Pedestal, FLinearColor(0.05f, 0.06f, 0.09f));
}

void AIkkiCharacterPreview::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// Seul le modèle tourne : le socle et la lumière restent en place.
	GetMesh()->AddLocalRotation(FRotator(0.f, TurnRate * DeltaSeconds, 0.f));
}
