#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MeasureMath.h"
#include "MeasureToolComponent.generated.h"

class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

USTRUCT()
struct FMeasureVisual
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Line;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> StartDot;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> EndDot;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> Label;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> LabelPlate;
};

UCLASS(ClassGroup = (SplatWalk), meta = (BlueprintSpawnableComponent))
class SPLATMEASURE_API UMeasureToolComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMeasureToolComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void SetAimSource(USceneComponent* InAimSource);
	void PlacePoint();
	void CancelPending();
	void ClearAll();
	void AddSpan(const FMeasureSpan& Span);

	const TArray<FMeasureSpan>& Spans() const { return CompletedSpans; }
	bool HasPendingStart() const { return PendingStart.IsSet(); }

	UPROPERTY(EditAnywhere, Category = "Measure")
	float MaxRangeCm = 5000.f;

	UPROPERTY(EditAnywhere, Category = "Measure")
	float LaserThicknessCm = 0.4f;

	UPROPERTY(EditAnywhere, Category = "Measure")
	float LineThicknessCm = 0.8f;

	UPROPERTY(EditAnywhere, Category = "Measure")
	float DotDiameterCm = 3.f;

	UPROPERTY(EditAnywhere, Category = "Measure")
	float LabelHeightPerDistance = 0.035f;

	UPROPERTY(EditAnywhere, Category = "Measure")
	FLinearColor LaserColor = FLinearColor(0.9f, 0.9f, 0.95f);

	UPROPERTY(EditAnywhere, Category = "Measure")
	FLinearColor AccentColor = FLinearColor(1.f, 0.62f, 0.1f);

	UPROPERTY(EditAnywhere, Category = "Measure")
	FLinearColor PlateColor = FLinearColor(0.015f, 0.015f, 0.02f);

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> AimSource;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> SphereMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> PlateMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> LaserMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> AccentMaterial;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> LaserBeam;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> LaserTip;

	UPROPERTY()
	FMeasureVisual PreviewVisual;

	UPROPERTY()
	TArray<FMeasureVisual> CompletedVisuals;

	TArray<FMeasureSpan> CompletedSpans;
	TOptional<FVector> PendingStart;
	TOptional<FVector> CurrentHit;

	UMaterialInstanceDynamic* MakeColorMaterial(const FLinearColor& Color);
	UStaticMeshComponent* MakeMeshComponent(UStaticMesh* Mesh, UMaterialInstanceDynamic* Material);
	UTextRenderComponent* MakeLabel();
	FMeasureVisual MakeVisual();
	void DestroyVisual(FMeasureVisual& Visual);
	void SetVisualVisible(const FMeasureVisual& Visual, bool bVisible);
	void UpdateVisual(const FMeasureVisual& Visual, const FMeasureSpan& Span, const FVector& ViewLocation);

	void UpdateLaser();
	FVector ViewLocation() const;
	static void PlaceSegment(UStaticMeshComponent* Segment, const FVector& From, const FVector& To, float ThicknessCm);
	static void PlaceDot(UStaticMeshComponent* Dot, const FVector& Location, float DiameterCm);
};
