#include "Flight/IkkiFlightComponent.h"

#include "Camera/IkkiCameraComponent.h"
#include "Combat/IkkiTurretComponent.h"
#include "Components/SceneComponent.h"
#include "Core/IkkiFlightMath.h"
#include "Core/IkkiNetLibrary.h"
#include "Flight/IkkiBoostComponent.h"
#include "Flight/IkkiGroundSkimComponent.h"
#include "Flight/IkkiHorizonComponent.h"
#include "Flight/IkkiLandingComponent.h"
#include "Flight/IkkiManeuverComponent.h"
#include "Flight/IkkiRollComponent.h"
#include "Flight/IkkiStrafeComponent.h"
#include "Formation/IkkiFormationFlightComponent.h"
#include "GameFramework/Actor.h"
#include "Skills/IkkiSkillComponent.h"

UIkkiFlightComponent::UIkkiFlightComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UIkkiFlightComponent::SetVisualRoot(USceneComponent* InVisualRoot)
{
	VisualRoot = InVisualRoot;
}

void UIkkiFlightComponent::AddSteerInput(const FVector2D& MouseDelta, const FVector2D& Limit)
{
	SteerCursor = MoveCursor(SteerCursor, MouseDelta, Limit);
}

FVector2D UIkkiFlightComponent::MoveCursor(const FVector2D& Cursor, const FVector2D& MouseDelta, const FVector2D& Limit) const
{
	const FVector2D Moved = Cursor + MouseDelta * Settings.MouseSensitivity;
	return FVector2D(FMath::Clamp(Moved.X, -Limit.X, Limit.X), FMath::Clamp(Moved.Y, -Limit.Y, Limit.Y));
}

void UIkkiFlightComponent::SetThrottle(EIkkiThrottle InThrottle)
{
	Throttle = InThrottle;
}

void UIkkiFlightComponent::SetSteerSuspended(bool bSuspended)
{
	bSteerSuspended = bSuspended;
}

void UIkkiFlightComponent::ResetState(const FVector& Location, float NewYaw)
{
	Orientation = FRotator(0.f, NewYaw, 0.f).Quaternion();
	Bank = 0.f;
	VisualPitch = 0.f;
	VisualYaw = 0.f;
	TurnLean = FVector::ZeroVector;
	TurnSteer = FVector2D::ZeroVector;
	SteerCursor = FVector2D::ZeroVector;
	Speed = Settings.NormalSpeed;
	if (UIkkiStrafeComponent* StrafeComponent = Strafe.Get())
	{
		StrafeComponent->ResetStrafe();
	}
	if (UIkkiRollComponent* RollComponent = Roll.Get())
	{
		RollComponent->ResetRoll();
	}
	if (UIkkiManeuverComponent* ManeuverComponent = Maneuver.Get())
	{
		ManeuverComponent->StopManeuver();
	}
	if (UIkkiBoostComponent* BoostComponent = Boost.Get())
	{
		BoostComponent->ResetBoost();
	}
	if (UIkkiFormationFlightComponent* FormationComponent = FormationFlight.Get())
	{
		FormationComponent->Stop();
	}
	if (UIkkiLandingComponent* LandingComponent = Landing.Get())
	{
		LandingComponent->Cancel();
	}
	SetFollowing(false);

	GetOwner()->SetActorLocationAndRotation(Location, Orientation);
	if (USceneComponent* Visual = VisualRoot.Get())
	{
		Visual->SetRelativeRotation(FRotator::ZeroRotator);
	}
}

void UIkkiFlightComponent::BeginPlay()
{
	Super::BeginPlay();

	Orientation = GetOwner()->GetActorQuat();
	Speed = Settings.NormalSpeed;
	SpeedWithoutSkim = Speed;
	Horizon = GetOwner()->FindComponentByClass<UIkkiHorizonComponent>();
	Strafe = GetOwner()->FindComponentByClass<UIkkiStrafeComponent>();
	Roll = GetOwner()->FindComponentByClass<UIkkiRollComponent>();
	Boost = GetOwner()->FindComponentByClass<UIkkiBoostComponent>();
	GroundSkim = GetOwner()->FindComponentByClass<UIkkiGroundSkimComponent>();
	Maneuver = GetOwner()->FindComponentByClass<UIkkiManeuverComponent>();
	Turret = GetOwner()->FindComponentByClass<UIkkiTurretComponent>();
	Skills = GetOwner()->FindComponentByClass<UIkkiSkillComponent>();
	Landing = GetOwner()->FindComponentByClass<UIkkiLandingComponent>();
	FormationFlight = GetOwner()->FindComponentByClass<UIkkiFormationFlightComponent>();
	CameraControl = GetOwner()->FindComponentByClass<UIkkiCameraComponent>();

	// Ces composants se mettent à jour avant que le vol ne déplace l'avion.
	for (UActorComponent* Helper : TArray<UActorComponent*>{ Strafe.Get(), Roll.Get(), Boost.Get(), GroundSkim.Get(), Maneuver.Get() })
	{
		if (Helper)
		{
			AddTickPrerequisiteComponent(Helper);
		}
	}
}

void UIkkiFlightComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// L'avion d'un autre joueur ne vole pas ici : il suit les positions reçues (UIkkiNetSyncComponent).
	if (!IkkiNet::IsLocallySimulated(GetOwner()))
	{
		return;
	}

	// Seul le vol libre fait tourner un peu la vue (UpdateRotation), et seul le vol la rapproche ; ailleurs elle revient.
	if (UIkkiCameraComponent* Camera = CameraControl.Get())
	{
		Camera->SetTurnLook(FVector2D::ZeroVector, Settings.TurnHeaviness);
		Camera->ClearFlightSpeed();
		Camera->SetReverseFollow(false);
	}

	const FVector PreviousLean = TurnLean;
	const FVector2D PreviousSteer = TurnSteer;
	TurnSteer = FVector2D::ZeroVector;
	TurnLean = FVector::ZeroVector; // Ailleurs qu'en vol libre, rien à garder.

	// Avant la tourelle : posé, le mode tourelle garde l'avion au sol.
	if (Landing.IsValid() && Landing->IsActive())
	{
		SetFollowing(false);
		FollowLanding(DeltaTime);
		return;
	}

	if (Turret.IsValid() && Turret->IsDeployed())
	{
		SetFollowing(false);
		Hover(DeltaTime);
		return;
	}

	if (UIkkiCameraComponent* Camera = CameraControl.Get())
	{
		Camera->SetFlightSpeed(FMath::Abs(Speed));
	}

	FIkkiFormationStep Step;
	const bool bUnderDome = UIkkiSkillComponent::IsDomeOn(GetOwner());
	SetFollowing(!bUnderDome && FormationFlight.IsValid() && FormationFlight->ComputeStep(DeltaTime, Step));
	if (bFollowing)
	{
		FollowFormation(Step, DeltaTime);
		return;
	}

	UpdateSpeed(DeltaTime);
	if (UIkkiCameraComponent* Camera = CameraControl.Get())
	{
		Camera->SetReverseFollow(Speed < 0.f);
	}
	TurnLean = PreviousLean;
	TurnSteer = PreviousSteer;
	UpdateRotation(DeltaTime);
	Move(DeltaTime);
}

bool UIkkiFlightComponent::WantsReverse() const
{
	return Throttle == EIkkiThrottle::Slow && !(Boost.IsValid() && Boost->IsBoosting()) && Skills.IsValid() && Skills->IsReverseOn() && !Skills->FindActiveDome();
}

float UIkkiFlightComponent::GetTargetSpeed() const
{
	if (WantsReverse())
	{
		return -Settings.NormalSpeed;
	}

	float Target = Settings.NormalSpeed;
	if (Boost.IsValid() && Boost->IsBoosting())
	{
		Target = Boost->Settings.BoostSpeed;
	}
	else if (Throttle == EIkkiThrottle::Slow)
	{
		Target = Settings.SlowSpeed;
	}
	else if (Throttle == EIkkiThrottle::Fast)
	{
		Target = Settings.FastSpeed;
	}

	return Target;
}

float UIkkiFlightComponent::GetAcceleration() const
{
	if (Boost.IsValid() && Boost->IsBoosting())
	{
		return Boost->Settings.BoostAcceleration;
	}
	return Speed < 0.f || WantsReverse() ? Settings.ReverseAcceleration : Settings.Acceleration;
}

float UIkkiFlightComponent::GetCoastDeceleration() const
{
	const float Braking = GetAcceleration();
	const float TopSpeed = Boost.IsValid() ? Boost->Settings.BoostSpeed : Settings.FastSpeed;
	// S maintenu (ou marche arrière à annuler) : vrai freinage.
	if (Throttle == EIkkiThrottle::Slow || Speed < 0.f || Settings.CoastTime <= KINDA_SMALL_NUMBER || TopSpeed <= Settings.NormalSpeed)
	{
		return Braking;
	}
	// Selon le moteur monté : la même durée pour un moteur lent ou rapide.
	return FMath::Min(Braking, (TopSpeed - Settings.NormalSpeed) / Settings.CoastTime);
}

float UIkkiFlightComponent::GetTurnRate() const
{
	// Selon la vitesse réelle, pas la touche : la maniabilité change en douceur pendant qu'on accélère ou qu'on freine.
	// En reculant, il tourne comme en avançant à la même vitesse.
	// Le bonus de rase-mottes n'y compte pas : l'avion remonterait mal d'un piqué. Après un choc, la vitesse réelle est la plus basse.
	const float TurnSpeed = FMath::Min(Speed, SpeedWithoutSkim);
	if (TurnSpeed <= Settings.NormalSpeed)
	{
		return FMath::GetMappedRangeValueClamped(FVector2D(Settings.SlowSpeed, Settings.NormalSpeed), FVector2D(Settings.SlowTurnRate, Settings.NormalTurnRate), FMath::Abs(TurnSpeed));
	}
	if (TurnSpeed <= Settings.FastSpeed || !Boost.IsValid())
	{
		return FMath::GetMappedRangeValueClamped(FVector2D(Settings.NormalSpeed, Settings.FastSpeed), FVector2D(Settings.NormalTurnRate, Settings.FastTurnRate), TurnSpeed);
	}
	return FMath::GetMappedRangeValueClamped(FVector2D(Settings.FastSpeed, Boost->Settings.BoostSpeed), FVector2D(Settings.FastTurnRate, Settings.BoostTurnRate), TurnSpeed);
}

void UIkkiFlightComponent::UpdateTurnRate(float DeltaTime)
{
	const float Wanted = GetTurnRate();
	// À cette rapidité, 95 % de la perte est faite au bout de TurnRateDropTime.
	const float DropSpeed = Wanted < TurnRate && Settings.TurnRateDropTime > KINDA_SMALL_NUMBER ? 3.f / Settings.TurnRateDropTime : 0.f;
	TurnRate = FMath::FInterpTo(TurnRate, Wanted, DeltaTime, DropSpeed);
}

FVector2D UIkkiFlightComponent::GetEffectiveSteer() const
{
	if (bSteerSuspended)
	{
		return FVector2D::ZeroVector;
	}

	// Zone morte appliquée sur chaque axe, puis remise à l'échelle 0..1.
	auto Shape = [this](float Value)
	{
		const float Magnitude = FMath::Max(0.f, (FMath::Abs(Value) - Settings.DeadZone) / (1.f - Settings.DeadZone));
		return FMath::Sign(Value) * Magnitude;
	};
	// Hors du grand cercle : virage maximal, dans la direction du curseur.
	const FVector2D InCircle = SteerCursor.SizeSquared() > 1.f ? SteerCursor.GetSafeNormal() : SteerCursor;
	const FVector2D Steer(Shape(InCircle.X), Shape(InCircle.Y));
	// Douce près du centre, entière au bord. Sur la longueur : la direction du virage ne change pas.
	return Steer * FMath::Pow(Steer.Size(), Settings.SteerCurve - 1.f);
}

void UIkkiFlightComponent::UpdateSpeed(float DeltaTime)
{
	if (UIkkiSkillComponent::IsDomeOn(GetOwner()) && Turret.IsValid())
	{
		// Tourelle de défense : il freine comme en mode tourelle, mais son nez suit encore la souris.
		Speed = FMath::FInterpConstantTo(Speed, 0.f, DeltaTime, Turret->Settings.BrakeDeceleration);
		SpeedWithoutSkim = Speed;
		return;
	}
	const float Target = GetTargetSpeed();
	// Au ras du sol, la vitesse possible est plus haute (pas en marche arrière : le bonus la freinerait).
	const float SkimBonus = GroundSkim.IsValid() && !WantsReverse() ? GroundSkim->GetSpeedBonus() : 0.f;
	const float Step = GetAcceleration();
	const float Coast = GetCoastDeceleration();
	SpeedWithoutSkim = FMath::FInterpConstantTo(SpeedWithoutSkim, Target, DeltaTime, SpeedWithoutSkim > Target ? Coast : Step);

	// L'inertie ne garde que la vitesse du moteur : le bonus de rase-mottes se perd aussi vite qu'avant en remontant.
	const float CoastingSpeed = FMath::Max(Target, SpeedWithoutSkim) + SkimBonus;
	if (Speed > CoastingSpeed)
	{
		Speed = FMath::FInterpConstantTo(Speed, CoastingSpeed, DeltaTime, Step);
		return;
	}
	const float FinalSpeed = Target + SkimBonus;
	Speed = FMath::FInterpConstantTo(Speed, FinalSpeed, DeltaTime, Speed > FinalSpeed ? Coast : Step);
}

void UIkkiFlightComponent::UpdateRotation(float DeltaTime)
{
	const float ManeuverTurn = Maneuver.IsValid() ? Maneuver->GetTurnStep() : 0.f;
	if (ManeuverTurn != 0.f)
	{
		// Volte-face : curseur au centre, pour garder le nez sur le poursuivant à la sortie.
		SteerCursor = FVector2D::ZeroVector;
		TurnSteer = FVector2D::ZeroVector;
	}

	const FVector2D Steer = GetEffectiveSteer();
	const float PitchSign = Settings.bInvertPitch ? -1.f : 1.f;

	if (UIkkiCameraComponent* Camera = CameraControl.Get())
	{
		Camera->SetTurnLook(FVector2D(Steer.X, PitchSign * Steer.Y), Settings.TurnHeaviness);
	}

	// Vaisseau lourd : sa direction suit la souris avec du retard. Vitesse 0 = tout de suite.
	const float TurnDelay = Settings.HeavyTurnDelay * (Settings.TurnHeaviness - 1.f);
	TurnSteer = FMath::Vector2DInterpTo(TurnSteer, Steer, DeltaTime, TurnDelay > KINDA_SMALL_NUMBER ? 1.f / TurnDelay : 0.f);

	UpdateTurnRate(DeltaTime);
	// Tangage et lacet autour des axes de l'avion : le nez ne s'arrête jamais en haut.
	const FRotator LocalTurn(PitchSign * TurnSteer.Y * TurnRate * Settings.PitchRateFactor * DeltaTime, TurnSteer.X * TurnRate * DeltaTime + ManeuverTurn, 0.f);
	Orientation = Orientation * LocalTurn.Quaternion();

	if (UIkkiHorizonComponent* HorizonComponent = Horizon.Get())
	{
		Orientation = IkkiFlightMath::RollAroundNose(Orientation, HorizonComponent->ComputeRollCorrection(Orientation, DeltaTime));
	}
	Orientation.Normalize();

	// En strafe, et tant que la glissade n'est pas finie, l'avion se penche et se redresse plus doucement.
	const bool bStrafing = Strafe.IsValid() && (Strafe->GetBank() != 0.f || Strafe->GetLateralSpeed() != 0.f);
	// Au-dessus de 1, la lourdeur est déjà dans TurnSteer ; en dessous, l'avion se penche plus vite.
	const float LeanFactor = FMath::Min(Settings.TurnHeaviness, 1.f);
	const float BankSpeed = bStrafing ? Strafe->Settings.StrafeBankInterpSpeed : Settings.TurnBankInterpSpeed / LeanFactor;
	const float NoseSpeed = Settings.BankInterpSpeed / LeanFactor;
	// L'inclinaison part de la commande qui fait tourner l'avion : jamais l'une sans l'autre, quelle que soit la lourdeur.
	const FVector WantedLean(
		ShapeTilt(TurnSteer.X, Settings.MaxBankAngle, Settings.TurnBankCurve),
		ShapeTilt(PitchSign * TurnSteer.Y, Settings.MaxVisualPitch, Settings.BankCurve),
		ShapeTilt(TurnSteer.X, Settings.MaxVisualYaw, Settings.VisualYawCurve));
	// Départ doux de l'inclinaison. Vitesse 0 = tout de suite.
	const float LeanDelay = Settings.LeanDelay * LeanFactor;
	TurnLean = FMath::VInterpTo(TurnLean, WantedLean, DeltaTime, LeanDelay > KINDA_SMALL_NUMBER ? 1.f / LeanDelay : 0.f);
	Bank = FMath::FInterpTo(Bank, ComputeTargetBank(static_cast<float>(TurnLean.X)), DeltaTime, BankSpeed);
	VisualPitch = FMath::FInterpTo(VisualPitch, static_cast<float>(TurnLean.Y), DeltaTime, NoseSpeed);
	VisualYaw = FMath::FInterpTo(VisualYaw, static_cast<float>(TurnLean.Z), DeltaTime, NoseSpeed);

	ApplyRotation();
}

float UIkkiFlightComponent::ShapeTilt(float Value, float MaxAngle, float Curve)
{
	return FMath::Sign(Value) * FMath::Pow(FMath::Abs(Value), Curve) * MaxAngle;
}

float UIkkiFlightComponent::ComputeTargetBank(float TurnBank) const
{
	const float StrafeBank = Strafe.IsValid() ? Strafe->GetBank() : 0.f;
	if (StrafeBank == 0.f)
	{
		return TurnBank;
	}

	// Le côté du strafe l'emporte : la souris peut pencher davantage du même côté, jamais redresser l'avion.
	return StrafeBank > 0.f ? FMath::Max(StrafeBank, TurnBank) : FMath::Min(StrafeBank, TurnBank);
}

void UIkkiFlightComponent::ApplyRotation()
{
	GetOwner()->SetActorRotation(Orientation);
	if (USceneComponent* Visual = VisualRoot.Get())
	{
		const float RollAngle = Roll.IsValid() ? Roll->GetVisualRoll() : 0.f;
		Visual->SetRelativeRotation(FRotator(VisualPitch, VisualYaw, Bank + RollAngle));
	}
}

float UIkkiFlightComponent::GetVisualRoll() const
{
	return VisualRoot.IsValid() ? VisualRoot->GetRelativeRotation().Roll : 0.f;
}

float UIkkiFlightComponent::GetVisualPitch() const
{
	return VisualRoot.IsValid() ? VisualRoot->GetRelativeRotation().Pitch : 0.f;
}

float UIkkiFlightComponent::GetVisualYaw() const
{
	return VisualRoot.IsValid() ? VisualRoot->GetRelativeRotation().Yaw : 0.f;
}

void UIkkiFlightComponent::SetFollowing(bool bNewFollowing)
{
	if (bFollowing == bNewFollowing)
	{
		return;
	}
	// La souris change de rôle (diriger / viser) : on repart du centre, sans virage brusque.
	bFollowing = bNewFollowing;
	SteerCursor = FVector2D::ZeroVector;
	if (UIkkiCameraComponent* Camera = CameraControl.Get())
	{
		Camera->SetAimOffset(false, FVector2D::ZeroVector);
	}
}

void UIkkiFlightComponent::FollowFormation(const FIkkiFormationStep& Step, float DeltaTime)
{
	Orientation = Step.Rotation;
	// Au-delà de l'inclinaison d'un virage, le chef fait un tonneau : chacun fait les siens (ils esquivent).
	const float TargetBank = FMath::Abs(Step.Bank) <= Settings.MaxBankAngle + 1.f ? Step.Bank : 0.f;
	Bank = FMath::FInterpTo(Bank, TargetBank, DeltaTime, Settings.BankInterpSpeed);
	VisualPitch = FMath::FInterpTo(VisualPitch, Step.Pitch, DeltaTime, Settings.BankInterpSpeed);
	VisualYaw = FMath::FInterpTo(VisualYaw, Step.Yaw, DeltaTime, Settings.BankInterpSpeed);
	ApplyRotation();

	const FVector Before = GetOwner()->GetActorLocation();
	FHitResult Hit;
	SweepMove(Step.Location - Before, Hit);
	// Vitesse réelle : en se décrochant, l'avion continue sur sa lancée.
	Speed = FVector::Dist(GetOwner()->GetActorLocation(), Before) / FMath::Max(DeltaTime, KINDA_SMALL_NUMBER);

	if (UIkkiCameraComponent* Camera = CameraControl.Get())
	{
		const FVector2D Aim = GetEffectiveSteer();
		const FIkkiFormationFlightSettings& Limits = FormationFlight->Settings;
		Camera->SetAimOffset(true, FVector2D(Aim.X * Limits.MaxAimYaw, (Settings.bInvertPitch ? -Aim.Y : Aim.Y) * Limits.MaxAimPitch));
	}
}

void UIkkiFlightComponent::FollowLanding(float DeltaTime)
{
	SteerCursor = FVector2D::ZeroVector; // En repartant, l'avion va tout droit.
	const FIkkiLandingStep Step = Landing->Advance(DeltaTime);
	Orientation = Step.Rotation;
	Speed = Step.Speed;
	Bank = FMath::FInterpTo(Bank, 0.f, DeltaTime, Settings.BankInterpSpeed);
	VisualPitch = FMath::FInterpTo(VisualPitch, 0.f, DeltaTime, Settings.BankInterpSpeed);
	VisualYaw = FMath::FInterpTo(VisualYaw, 0.f, DeltaTime, Settings.BankInterpSpeed);
	ApplyRotation();
	// Sans test de collision : la sphère de l'avion, plus grosse que lui, toucherait le sol. L'atterrissage teste lui-même les obstacles.
	GetOwner()->SetActorLocation(Step.Location);
}

void UIkkiFlightComponent::Hover(float DeltaTime)
{
	const FIkkiTurretSettings& Limits = Turret->Settings;
	SteerCursor = FVector2D::ZeroVector; // En repartant, l'avion va tout droit.
	Speed = FMath::FInterpConstantTo(Speed, 0.f, DeltaTime, Limits.BrakeDeceleration);
	Orientation = FMath::QInterpTo(Orientation, FRotator(0.f, Orientation.Rotator().Yaw, 0.f).Quaternion(), DeltaTime, Limits.LevelSpeed);
	Bank = FMath::FInterpTo(Bank, 0.f, DeltaTime, Limits.LevelSpeed);
	VisualPitch = FMath::FInterpTo(VisualPitch, 0.f, DeltaTime, Limits.LevelSpeed);
	VisualYaw = FMath::FInterpTo(VisualYaw, 0.f, DeltaTime, Limits.LevelSpeed);
	ApplyRotation();

	if (Speed != 0.f)
	{
		FHitResult Hit;
		SweepMove(GetOwner()->GetActorForwardVector() * Speed * DeltaTime, Hit);
		if (Hit.bBlockingHit)
		{
			HandleImpact(Hit);
		}
	}
}

void UIkkiFlightComponent::Move(float DeltaTime)
{
	AActor* OwningActor = GetOwner();
	const float LateralSpeed = UIkkiSkillComponent::IsDomeOn(OwningActor) ? 0.f
		: (Strafe.IsValid() ? Strafe->GetLateralSpeed() : 0.f) + (Roll.IsValid() ? Roll->GetLateralSpeed() : 0.f);
	// Saut arrière : l'avion recule ; Speed reste celle avec laquelle il repart.
	const float ForwardSpeed = Maneuver.IsValid() && Maneuver->IsJumpingBack() ? -Maneuver->GetBackSpeed() : Speed;
	const FVector Velocity = OwningActor->GetActorForwardVector() * ForwardSpeed + OwningActor->GetActorRightVector() * LateralSpeed;

	FHitResult Hit;
	SweepMove(Velocity * DeltaTime, Hit);
	if (Hit.bBlockingHit)
	{
		HandleImpact(Hit);
	}
}

void UIkkiFlightComponent::SweepMove(const FVector& Delta, FHitResult& OutHit)
{
	// Collision par sphère (comme l'ancien jeu : pas de collision au polygone près).
	// En cas de choc, l'avion glisse le long de l'obstacle au lieu de s'arrêter net.
	AActor* OwningActor = GetOwner();
	OwningActor->AddActorWorldOffset(Delta, true, &OutHit);
	if (!OutHit.bBlockingHit)
	{
		return;
	}

	// Déjà enfoncé dans un obstacle : on ressort d'abord, sans test de collision.
	if (OutHit.bStartPenetrating)
	{
		OwningActor->AddActorWorldOffset(OutHit.Normal * (OutHit.PenetrationDepth + 10.f), false);
		return;
	}

	const FVector Remaining = Delta * (1.f - OutHit.Time);
	OwningActor->AddActorWorldOffset(FVector::VectorPlaneProject(Remaining, OutHit.Normal), true);
}

void UIkkiFlightComponent::HandleImpact(const FHitResult& Hit)
{
	// Choc de face : grosse perte de vitesse. Frottement rasant : presque rien.
	const float Frontal = FMath::Abs(FVector::DotProduct(GetOwner()->GetActorForwardVector(), Hit.Normal));
	Speed *= FMath::Lerp(1.f, Settings.ImpactSpeedFactor, Frontal);
	OnImpact.Broadcast(Hit, Frontal);

	// Un choc arrête le saut arrière.
	const bool bBackward = Maneuver.IsValid() && Maneuver->IsJumpingBack();
	const bool bReversing = !bBackward && Speed < 0.f;
	if (bBackward)
	{
		Maneuver->StopManeuver();
	}

	if (UIkkiStrafeComponent* StrafeComponent = Strafe.Get())
	{
		StrafeComponent->ResetStrafe();
	}

	// Surface plutôt horizontale : le sol ou le plafond de la zone.
	if (FMath::Abs(Hit.Normal.Z) > 0.5f)
	{
		BounceOffFloor(Hit.Normal.Z > 0.f, bReversing);
		return;
	}

	// Mur touché en marche arrière : l'avion est repoussé vers l'avant, sans changer de cap.
	if (bReversing)
	{
		Speed = Frontal > Settings.WallBounceMinFrontal ? -Speed : Speed;
		return;
	}

	// Contre un mur ou une colonne, pas trop en rasant : l'avion rebondit, son cap est réfléchi.
	// Touché en reculant : le nez s'éloigne déjà du mur, il repart simplement.
	if (!bBackward && Frontal > Settings.WallBounceMinFrontal)
	{
		FVector WallNormal = Hit.Normal;
		WallNormal.Z = 0.f;
		const FVector Bounced = Orientation.GetForwardVector().MirrorByVector(WallNormal.GetSafeNormal());
		Orientation = FRotationMatrix::MakeFromXZ(Bounced, Orientation.GetUpVector()).ToQuat();
		SteerCursor.X = 0.f;
		TurnSteer.X = 0.f;
		GetOwner()->SetActorRotation(Orientation);
	}
}

void UIkkiFlightComponent::BounceOffFloor(bool bGround, bool bReversing)
{
	const FRotator Current = Orientation.Rotator();
	const float NewRoll = bGround ? 0.f : Current.Roll; // Au sol, l'avion se remet aussi à plat.
	// En avant, s'éloigner du sol = nez en haut ; en arrière, c'est l'inverse. Le curseur ne ramène plus vers l'obstacle.
	if (bGround != bReversing)
	{
		Orientation = FRotator(FMath::Max(Current.Pitch, Settings.GroundBouncePitch), Current.Yaw, NewRoll).Quaternion();
		SteerCursor.Y = FMath::Max(SteerCursor.Y, 0.f);
		TurnSteer.Y = FMath::Max(TurnSteer.Y, 0.f);
	}
	else
	{
		Orientation = FRotator(FMath::Min(Current.Pitch, -Settings.GroundBouncePitch), Current.Yaw, NewRoll).Quaternion();
		SteerCursor.Y = FMath::Min(SteerCursor.Y, 0.f);
		TurnSteer.Y = FMath::Min(TurnSteer.Y, 0.f);
	}
	GetOwner()->SetActorRotation(Orientation);
}
