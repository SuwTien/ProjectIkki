#include "Town/IkkiTownCharacter.h"

#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Characters/IkkiLookCatalog.h"
#include "Characters/IkkiLookComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IkkiVisualLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/SpringArmComponent.h"
#include "Town/IkkiInteractComponent.h"
#include "Town/IkkiWalkComponent.h"
#include "Town/IkkiWalkCycleComponent.h"
#include "UI/NameTags/IkkiNameTagComponent.h"

AIkkiTownCharacter::AIkkiTownCharacter()
{
	GetCapsuleComponent()->InitCapsuleSize(35.f, HalfHeight);
	// Les joueurs se traversent (personne ne bloque un passage) et ne gênent pas la caméra des autres.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	// Le corps suit la direction de marche, pas la caméra.
	bUseControllerRotationYaw = false;

	SetNetUpdateFrequency(30.f);

	CreateBody();

	CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
	CameraArm->SetupAttachment(GetCapsuleComponent());
	CameraArm->SetRelativeLocation(FVector(0.f, 0.f, 70.f));
	CameraArm->TargetArmLength = 500.f;
	CameraArm->bUsePawnControlRotation = true;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraArm, USpringArmComponent::SocketName);

	Walk = CreateDefaultSubobject<UIkkiWalkComponent>(TEXT("Walk"));
	WalkCycle = CreateDefaultSubobject<UIkkiWalkCycleComponent>(TEXT("WalkCycle"));
	Look = CreateDefaultSubobject<UIkkiLookComponent>(TEXT("Look"));
	Interact = CreateDefaultSubobject<UIkkiInteractComponent>(TEXT("Interact"));
	NameTag = CreateDefaultSubobject<UIkkiNameTagComponent>(TEXT("NameTag"));
	NameTag->SetKind(EIkkiNameTagKind::TownPlayer);
}

void AIkkiTownCharacter::CreateBody()
{
	// Les modèles d'Unreal regardent vers +Y : le mesh est tourné d'un quart de tour.
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -HalfHeight), FRotator(0.f, -90.f, 0.f));

	// La silhouette est accrochée au mesh : c'est lui qu'Unreal lisse pour les autres joueurs.
	ShapeRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ShapeRoot"));
	ShapeRoot->SetupAttachment(GetMesh());
	ShapeRoot->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	USceneComponent* Body = ShapeRoot;

	// Origine aux pieds, axe X = avant ; le cube de base fait 100 cm de côté.
	ClothBlocks.Add(UIkkiVisualLibrary::CreateBlock(this, Body, TEXT("Torso"), FVector(0.f, 0.f, 113.f), FVector(0.26f, 0.44f, 0.6f), false));
	UStaticMeshComponent* Head = UIkkiVisualLibrary::CreateBlock(this, Body, TEXT("Head"), FVector(0.f, 0.f, 160.f), FVector(0.34f), false);
	Head->SetStaticMesh(UIkkiVisualLibrary::GetBasicShape(TEXT("Sphere")));
	SkinBlocks.Add(Head);
	DarkBlocks.Add(UIkkiVisualLibrary::CreateBlock(this, Body, TEXT("Visor"), FVector(13.f, 0.f, 163.f), FVector(0.1f, 0.26f, 0.09f), false));

	CreateLimb(TEXT("LegLeftPivot"), TEXT("LegLeft"), FVector(0.f, -12.f, 84.f), 0.17f, 84.f, DarkBlocks);
	CreateLimb(TEXT("LegRightPivot"), TEXT("LegRight"), FVector(0.f, 12.f, 84.f), 0.17f, 84.f, DarkBlocks);
	CreateLimb(TEXT("ArmLeftPivot"), TEXT("ArmLeft"), FVector(0.f, -29.f, 140.f), 0.12f, 58.f, ClothBlocks);
	CreateLimb(TEXT("ArmRightPivot"), TEXT("ArmRight"), FVector(0.f, 29.f, 140.f), 0.12f, 58.f, ClothBlocks);
}

void AIkkiTownCharacter::CreateLimb(const TCHAR* PivotName, const TCHAR* BlockName, const FVector& PivotLocation, float Width, float Length,
	TArray<TObjectPtr<UStaticMeshComponent>>& OutBlocks)
{
	USceneComponent* Pivot = CreateDefaultSubobject<USceneComponent>(PivotName);
	Pivot->SetupAttachment(ShapeRoot);
	Pivot->SetRelativeLocation(PivotLocation);
	LimbPivots.Add(Pivot);
	OutBlocks.Add(UIkkiVisualLibrary::CreateBlock(this, Pivot, BlockName, FVector(0.f, 0.f, -Length * 0.5f), FVector(Width, Width, Length / 100.f), false));
}

void AIkkiTownCharacter::BeginPlay()
{
	Super::BeginPlay();

	PaintBody();
	Look->OnChanged.AddUObject(this, &AIkkiTownCharacter::ShowLook);
	ShowLook();
}

void AIkkiTownCharacter::ShowLook()
{
	const bool bHasModel = ApplyModel();
	ShapeRoot->SetVisibility(!bHasModel, true);
	WalkCycle->SetComponentTickEnabled(!bHasModel);
}

bool AIkkiTownCharacter::ApplyModel()
{
	const UGameInstance* GameInstance = GetGameInstance();
	const UIkkiLookCatalog* Catalog = GameInstance ? GameInstance->GetSubsystem<UIkkiLookCatalog>() : nullptr;
	const FIkkiCharacterLook* Chosen = Catalog ? Catalog->FindOrDefault(Look->GetLookId()) : nullptr;
	USkeletalMesh* Model = Chosen ? Chosen->Mesh.LoadSynchronous() : nullptr;
	GetMesh()->SetSkeletalMesh(Model);
	if (!Model)
	{
		return false;
	}
	if (UClass* Animation = Chosen->Animation.LoadSynchronous())
	{
		GetMesh()->SetAnimInstanceClass(Animation);
	}
	return true;
}

void AIkkiTownCharacter::PaintBody()
{
	auto Paint = [](const TArray<TObjectPtr<UStaticMeshComponent>>& Blocks, const FLinearColor& Color)
	{
		for (UStaticMeshComponent* Block : Blocks)
		{
			UIkkiVisualLibrary::ApplyColor(Block, Color);
		}
	};
	Paint(ClothBlocks, UIkkiVisualLibrary::GetShipColor());
	Paint(SkinBlocks, FLinearColor(0.75f, 0.5f, 0.35f));
	Paint(DarkBlocks, FLinearColor(0.05f, 0.06f, 0.09f));

	// Bras et jambes opposés vont ensemble.
	static const float Sides[] = { 1.f, -1.f, -1.f, 1.f };
	for (int32 Index = 0; Index < LimbPivots.Num(); ++Index)
	{
		WalkCycle->AddLimb(LimbPivots[Index], Sides[Index % UE_ARRAY_COUNT(Sides)]);
	}
}
