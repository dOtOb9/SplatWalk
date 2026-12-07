#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "SplatWalkPawn.generated.h"

class UCameraComponent;
class UMotionControllerComponent;
class UStaticMeshComponent;
class UMeasureToolComponent;

UCLASS()
class SPLATWALK_API ASplatWalkPawn : public APawn
{
	GENERATED_BODY()

public:
	ASplatWalkPawn();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UMeasureToolComponent* GetMeasureTool() const { return MeasureTool; }

	UPROPERTY(EditAnywhere, Category = "Walk")
	float WalkSpeed = 150.f;

	UPROPERTY(EditAnywhere, Category = "Walk")
	float StepHeight = 45.f;

	UPROPERTY(EditAnywhere, Category = "Walk")
	float BodyRadius = 20.f;

	UPROPERTY(EditAnywhere, Category = "Walk")
	float SnapTurnDegrees = 30.f;

	UPROPERTY(EditAnywhere, Category = "Walk")
	float DesktopEyeHeight = 165.f;

	UPROPERTY(EditAnywhere, Category = "Walk")
	float FallSpeed = 600.f;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> TrackingOrigin;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UMotionControllerComponent> LeftHand;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UMotionControllerComponent> RightHand;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UMotionControllerComponent> RightAim;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UMeasureToolComponent> MeasureTool;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> LeftHandMarker;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> RightHandMarker;

	FVector2D MoveInput = FVector2D::ZeroVector;
	bool bSnapTurnArmed = true;
	bool bUsingHmd = false;
	bool bFollowGround = true;

	void ApplyCommandLineStartView();

	void SetMoveForward(float Value);
	void SetMoveRight(float Value);
	void HandleSnapTurn(float Value);
	void HandleLookYaw(float Value);
	void HandleLookPitch(float Value);
	void HandleMeasurePlace();
	void HandleMeasureCancel();
	void HandleMeasureClear();

	FVector HeadLocation() const;
	FVector HorizontalMoveDirection() const;
	void MoveHorizontally(const FVector& Delta);
	void FollowGround(float DeltaSeconds);
	void RotateAroundHead(float YawDegrees);
	bool TraceGround(const FVector& HeadXY, float FromZ, FHitResult& OutHit) const;
};
