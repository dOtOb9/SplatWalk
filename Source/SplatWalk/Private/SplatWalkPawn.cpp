#include "SplatWalkPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "IMotionController.h"
#include "MeasureToolComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "MotionControllerComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float SnapTurnPressThreshold = 0.7f;
	constexpr float SnapTurnReleaseThreshold = 0.3f;
	constexpr float GroundSearchDepth = 2000.f;
	constexpr float DesktopLookSensitivity = 1.f;
	constexpr float MinDesktopPitch = -85.f;
	constexpr float MaxDesktopPitch = 85.f;
}

ASplatWalkPawn::ASplatWalkPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessPlayer = EAutoReceiveInput::Player0;

	TrackingOrigin = CreateDefaultSubobject<USceneComponent>(TEXT("TrackingOrigin"));
	RootComponent = TrackingOrigin;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(TrackingOrigin);
	Camera->bLockToHmd = true;

	LeftHand = CreateDefaultSubobject<UMotionControllerComponent>(TEXT("LeftHand"));
	LeftHand->SetupAttachment(TrackingOrigin);
	LeftHand->SetTrackingMotionSource(IMotionController::LeftHandSourceId);

	RightHand = CreateDefaultSubobject<UMotionControllerComponent>(TEXT("RightHand"));
	RightHand->SetupAttachment(TrackingOrigin);
	RightHand->SetTrackingMotionSource(IMotionController::RightHandSourceId);

	RightAim = CreateDefaultSubobject<UMotionControllerComponent>(TEXT("RightAim"));
	RightAim->SetupAttachment(TrackingOrigin);
	RightAim->SetTrackingMotionSource(FName(TEXT("RightAim")));

	MeasureTool = CreateDefaultSubobject<UMeasureToolComponent>(TEXT("MeasureTool"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	auto MakeMarker = [this](const TCHAR* Name, UMotionControllerComponent* Hand)
	{
		UStaticMeshComponent* Marker = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Marker->SetupAttachment(Hand);
		Marker->SetRelativeScale3D(FVector(0.06f));
		Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Marker->CastShadow = false;
		return Marker;
	};
	LeftHandMarker = MakeMarker(TEXT("LeftHandMarker"), LeftHand);
	RightHandMarker = MakeMarker(TEXT("RightHandMarker"), RightHand);
	if (SphereMesh.Succeeded())
	{
		LeftHandMarker->SetStaticMesh(SphereMesh.Object);
		RightHandMarker->SetStaticMesh(SphereMesh.Object);
	}
}

void ASplatWalkPawn::BeginPlay()
{
	Super::BeginPlay();

	bUsingHmd = UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();
	if (bUsingHmd)
	{
		UHeadMountedDisplayFunctionLibrary::SetTrackingOrigin(EHMDTrackingOrigin::LocalFloor);
	}
	else
	{
		Camera->SetRelativeLocation(FVector(0.f, 0.f, DesktopEyeHeight));
	}
	LeftHandMarker->SetVisibility(bUsingHmd);
	RightHandMarker->SetVisibility(bUsingHmd);
	MeasureTool->SetAimSource(bUsingHmd ? static_cast<USceneComponent*>(RightAim) : static_cast<USceneComponent*>(Camera));
	ApplyCommandLineStartView();
}

void ASplatWalkPawn::ApplyCommandLineStartView()
{
	const TCHAR* CommandLine = FCommandLine::Get();
	FVector Start = GetActorLocation();
	const bool bHasStart = FParse::Value(CommandLine, TEXT("StartX="), Start.X) | FParse::Value(CommandLine, TEXT("StartY="), Start.Y) | FParse::Value(CommandLine, TEXT("StartZ="), Start.Z);
	if (bHasStart)
	{
		SetActorLocation(Start);
	}
	float Yaw = 0.f;
	if (FParse::Value(CommandLine, TEXT("StartYaw="), Yaw))
	{
		SetActorRotation(FRotator(0.f, Yaw, 0.f));
	}
	float Pitch = 0.f;
	if (FParse::Value(CommandLine, TEXT("StartPitch="), Pitch) && !bUsingHmd)
	{
		Camera->SetRelativeRotation(FRotator(Pitch, 0.f, 0.f));
	}
	bFollowGround = !FParse::Param(CommandLine, TEXT("NoGravity"));
}

void ASplatWalkPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &ASplatWalkPawn::SetMoveForward);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &ASplatWalkPawn::SetMoveRight);
	PlayerInputComponent->BindAxis(TEXT("SnapTurn"), this, &ASplatWalkPawn::HandleSnapTurn);
	PlayerInputComponent->BindAxis(TEXT("LookYaw"), this, &ASplatWalkPawn::HandleLookYaw);
	PlayerInputComponent->BindAxis(TEXT("LookPitch"), this, &ASplatWalkPawn::HandleLookPitch);
	PlayerInputComponent->BindAction(TEXT("MeasurePlace"), IE_Pressed, this, &ASplatWalkPawn::HandleMeasurePlace);
	PlayerInputComponent->BindAction(TEXT("MeasureCancel"), IE_Pressed, this, &ASplatWalkPawn::HandleMeasureCancel);
	PlayerInputComponent->BindAction(TEXT("MeasureClear"), IE_Pressed, this, &ASplatWalkPawn::HandleMeasureClear);
}

void ASplatWalkPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FVector2D ClampedInput = MoveInput.GetSafeNormal() * FMath::Min(1.f, MoveInput.Size());
	if (!ClampedInput.IsNearlyZero())
	{
		const FVector Forward = HorizontalMoveDirection();
		const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward);
		MoveHorizontally((Forward * ClampedInput.X + Right * ClampedInput.Y) * WalkSpeed * DeltaSeconds);
	}
	if (bFollowGround)
	{
		FollowGround(DeltaSeconds);
	}
}

void ASplatWalkPawn::SetMoveForward(float Value)
{
	MoveInput.X = Value;
}

void ASplatWalkPawn::SetMoveRight(float Value)
{
	MoveInput.Y = Value;
}

void ASplatWalkPawn::HandleSnapTurn(float Value)
{
	if (bSnapTurnArmed && FMath::Abs(Value) > SnapTurnPressThreshold)
	{
		RotateAroundHead(FMath::Sign(Value) * SnapTurnDegrees);
		bSnapTurnArmed = false;
	}
	else if (FMath::Abs(Value) < SnapTurnReleaseThreshold)
	{
		bSnapTurnArmed = true;
	}
}

void ASplatWalkPawn::HandleLookYaw(float Value)
{
	if (!bUsingHmd && Value != 0.f)
	{
		RotateAroundHead(Value * DesktopLookSensitivity);
	}
}

void ASplatWalkPawn::HandleLookPitch(float Value)
{
	if (!bUsingHmd && Value != 0.f)
	{
		FRotator Rotation = Camera->GetRelativeRotation();
		Rotation.Pitch = FMath::Clamp(Rotation.Pitch + Value * DesktopLookSensitivity, MinDesktopPitch, MaxDesktopPitch);
		Camera->SetRelativeRotation(Rotation);
	}
}

FVector ASplatWalkPawn::HeadLocation() const
{
	return Camera->GetComponentLocation();
}

FVector ASplatWalkPawn::HorizontalMoveDirection() const
{
	const FVector Facing = Camera->GetForwardVector();
	const FVector Flat(Facing.X, Facing.Y, 0.f);
	return Flat.IsNearlyZero() ? GetActorForwardVector() : Flat.GetSafeNormal();
}

void ASplatWalkPawn::MoveHorizontally(const FVector& Delta)
{
	const FVector Head = HeadLocation();
	const FVector BodyStart(Head.X, Head.Y, GetActorLocation().Z + StepHeight + BodyRadius);
	const FCollisionShape Body = FCollisionShape::MakeSphere(BodyRadius);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SplatWalkMove), false, this);

	FVector Remaining = Delta;
	FVector Applied = FVector::ZeroVector;
	for (int32 Attempt = 0; Attempt < 2 && !Remaining.IsNearlyZero(); ++Attempt)
	{
		const FVector From = BodyStart + Applied;
		FHitResult Hit;
		if (!GetWorld()->SweepSingleByChannel(Hit, From, From + Remaining, FQuat::Identity, ECC_Pawn, Body, Params))
		{
			Applied += Remaining;
			break;
		}
		Applied += Remaining * Hit.Time;
		const FVector WallNormal = FVector(Hit.ImpactNormal.X, Hit.ImpactNormal.Y, 0.f).GetSafeNormal();
		Remaining = FVector::VectorPlaneProject(Remaining * (1.f - Hit.Time), WallNormal);
	}
	AddActorWorldOffset(FVector(Applied.X, Applied.Y, 0.f));
}

bool ASplatWalkPawn::TraceGround(const FVector& HeadXY, float FromZ, FHitResult& OutHit) const
{
	const FVector Start(HeadXY.X, HeadXY.Y, FromZ);
	const FVector End(HeadXY.X, HeadXY.Y, FromZ - GroundSearchDepth);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SplatWalkGround), false, this);
	return GetWorld()->LineTraceSingleByChannel(OutHit, Start, End, ECC_Pawn, Params);
}

void ASplatWalkPawn::FollowGround(float DeltaSeconds)
{
	const float FloorZ = GetActorLocation().Z;
	FHitResult Hit;
	if (!TraceGround(HeadLocation(), FloorZ + StepHeight, Hit))
	{
		return;
	}
	const float TargetZ = Hit.ImpactPoint.Z;
	const float NewZ = TargetZ >= FloorZ ? TargetZ : FMath::Max(TargetZ, FloorZ - FallSpeed * DeltaSeconds);
	FVector Location = GetActorLocation();
	Location.Z = NewZ;
	SetActorLocation(Location);
}

void ASplatWalkPawn::RotateAroundHead(float YawDegrees)
{
	const FVector Pivot = HeadLocation();
	const FVector Offset = GetActorLocation() - Pivot;
	const FVector Rotated = FRotator(0.f, YawDegrees, 0.f).RotateVector(Offset);
	SetActorLocation(FVector(Pivot.X + Rotated.X, Pivot.Y + Rotated.Y, GetActorLocation().Z));
	AddActorWorldRotation(FRotator(0.f, YawDegrees, 0.f));
}

void ASplatWalkPawn::HandleMeasurePlace()
{
	MeasureTool->PlacePoint();
}

void ASplatWalkPawn::HandleMeasureCancel()
{
	MeasureTool->CancelPending();
}

void ASplatWalkPawn::HandleMeasureClear()
{
	MeasureTool->ClearAll();
}
