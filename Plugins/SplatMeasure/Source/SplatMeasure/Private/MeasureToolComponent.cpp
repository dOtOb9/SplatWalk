#include "MeasureToolComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float BasicShapeSizeCm = 100.f;
	const FName ColorParameter(TEXT("Color"));
	constexpr float LabelLiftCm = 4.f;
	constexpr float LabelPullTowardViewer = 0.3f;
	constexpr float LineThicknessPerDistance = 0.0015f;
	constexpr float PlatePaddingRatio = 0.35f;
	constexpr float PlateDepthCm = 0.1f;
	constexpr float PlateBehindTextCm = 0.2f;
}

UMeasureToolComponent::UMeasureToolComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	CubeMesh = Cube.Object;
	CylinderMesh = Cylinder.Object;
	SphereMesh = Sphere.Object;
}

void UMeasureToolComponent::BeginPlay()
{
	Super::BeginPlay();
	LaserMaterial = MakeColorMaterial(LaserColor);
	AccentMaterial = MakeColorMaterial(AccentColor);
	PlateMaterial = MakeColorMaterial(PlateColor);
	LaserBeam = MakeMeshComponent(CylinderMesh, LaserMaterial);
	LaserTip = MakeMeshComponent(SphereMesh, AccentMaterial);
	PreviewVisual = MakeVisual();
	SetVisualVisible(PreviewVisual, false);
}

void UMeasureToolComponent::SetAimSource(USceneComponent* InAimSource)
{
	AimSource = InAimSource;
}

void UMeasureToolComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateLaser();

	const FVector View = ViewLocation();
	const bool bShowPreview = PendingStart.IsSet() && CurrentHit.IsSet();
	SetVisualVisible(PreviewVisual, bShowPreview);
	if (bShowPreview)
	{
		UpdateVisual(PreviewVisual, FMeasureSpan{ *PendingStart, *CurrentHit }, View);
	}
	for (int32 Index = 0; Index < CompletedSpans.Num(); ++Index)
	{
		UpdateVisual(CompletedVisuals[Index], CompletedSpans[Index], View);
	}
}

void UMeasureToolComponent::PlacePoint()
{
	if (!CurrentHit.IsSet())
	{
		return;
	}
	if (!PendingStart.IsSet())
	{
		PendingStart = CurrentHit;
		return;
	}
	AddSpan(FMeasureSpan{ *PendingStart, *CurrentHit });
	PendingStart.Reset();
}

void UMeasureToolComponent::CancelPending()
{
	PendingStart.Reset();
}

void UMeasureToolComponent::ClearAll()
{
	PendingStart.Reset();
	for (FMeasureVisual& Visual : CompletedVisuals)
	{
		DestroyVisual(Visual);
	}
	CompletedVisuals.Reset();
	CompletedSpans.Reset();
}

void UMeasureToolComponent::AddSpan(const FMeasureSpan& Span)
{
	CompletedSpans.Add(Span);
	CompletedVisuals.Add(MakeVisual());
	UpdateVisual(CompletedVisuals.Last(), Span, ViewLocation());
}

void UMeasureToolComponent::UpdateLaser()
{
	CurrentHit.Reset();
	if (!AimSource)
	{
		LaserBeam->SetVisibility(false);
		LaserTip->SetVisibility(false);
		return;
	}
	const FVector Origin = AimSource->GetComponentLocation();
	const FVector End = Origin + AimSource->GetForwardVector() * MaxRangeCm;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(MeasureLaser), true, GetOwner());
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Origin, End, ECC_Visibility, Params))
	{
		CurrentHit = Hit.ImpactPoint;
	}
	const FVector BeamEnd = CurrentHit.Get(End);
	LaserBeam->SetVisibility(true);
	PlaceSegment(LaserBeam, Origin, BeamEnd, LaserThicknessCm);
	LaserTip->SetVisibility(CurrentHit.IsSet());
	if (CurrentHit.IsSet())
	{
		PlaceDot(LaserTip, *CurrentHit, DotDiameterCm);
	}
}

FVector UMeasureToolComponent::ViewLocation() const
{
	const APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	if (Controller && Controller->PlayerCameraManager)
	{
		return Controller->PlayerCameraManager->GetCameraLocation();
	}
	return GetOwner()->GetActorLocation();
}

UMaterialInstanceDynamic* UMeasureToolComponent::MakeColorMaterial(const FLinearColor& Color)
{
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Base, this);
	Material->SetVectorParameterValue(ColorParameter, Color);
	return Material;
}

UStaticMeshComponent* UMeasureToolComponent::MakeMeshComponent(UStaticMesh* Mesh, UMaterialInstanceDynamic* Material)
{
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(GetOwner());
	Component->SetStaticMesh(Mesh);
	Component->SetMaterial(0, Material);
	Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Component->CastShadow = false;
	Component->SetUsingAbsoluteLocation(true);
	Component->SetUsingAbsoluteRotation(true);
	Component->SetUsingAbsoluteScale(true);
	Component->RegisterComponent();
	return Component;
}

UTextRenderComponent* UMeasureToolComponent::MakeLabel()
{
	UTextRenderComponent* Label = NewObject<UTextRenderComponent>(GetOwner());
	Label->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/UnlitText.UnlitText")));
	Label->SetTextRenderColor(AccentColor.ToFColor(true));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetVerticalAlignment(EVRTA_TextCenter);
	Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Label->CastShadow = false;
	Label->SetUsingAbsoluteLocation(true);
	Label->SetUsingAbsoluteRotation(true);
	Label->RegisterComponent();
	return Label;
}

FMeasureVisual UMeasureToolComponent::MakeVisual()
{
	FMeasureVisual Visual;
	Visual.Line = MakeMeshComponent(CylinderMesh, AccentMaterial);
	Visual.StartDot = MakeMeshComponent(SphereMesh, AccentMaterial);
	Visual.EndDot = MakeMeshComponent(SphereMesh, AccentMaterial);
	Visual.Label = MakeLabel();
	Visual.LabelPlate = MakeMeshComponent(CubeMesh, PlateMaterial);
	return Visual;
}

void UMeasureToolComponent::DestroyVisual(FMeasureVisual& Visual)
{
	for (UPrimitiveComponent* Part : TArray<UPrimitiveComponent*>{ Visual.Line, Visual.StartDot, Visual.EndDot, Visual.Label, Visual.LabelPlate })
	{
		if (Part)
		{
			Part->DestroyComponent();
		}
	}
	Visual = FMeasureVisual();
}

void UMeasureToolComponent::SetVisualVisible(const FMeasureVisual& Visual, bool bVisible)
{
	Visual.Line->SetVisibility(bVisible);
	Visual.StartDot->SetVisibility(bVisible);
	Visual.EndDot->SetVisibility(bVisible);
	Visual.Label->SetVisibility(bVisible);
	Visual.LabelPlate->SetVisibility(bVisible);
}

void UMeasureToolComponent::UpdateVisual(const FMeasureVisual& Visual, const FMeasureSpan& Span, const FVector& View)
{
	PlaceDot(Visual.StartDot, Span.Start, DotDiameterCm);
	PlaceDot(Visual.EndDot, Span.End, DotDiameterCm);

	const FVector Midpoint = Span.Midpoint();
	const float LineThickness = FMath::Max(LineThicknessCm, FVector::Distance(View, Midpoint) * LineThicknessPerDistance);
	PlaceSegment(Visual.Line, Span.Start, Span.End, LineThickness);

	const FVector Anchor = Midpoint + FVector(0.f, 0.f, LabelLiftCm);
	const FVector LabelLocationBase = FMath::Lerp(Anchor, View, LabelPullTowardViewer);
	const float ViewDistance = FVector::Distance(View, LabelLocationBase);
	const float TextHeight = FMath::Max(0.5f, ViewDistance * LabelHeightPerDistance);
	const float Padding = TextHeight * PlatePaddingRatio;
	const FVector LabelLocation = LabelLocationBase + FVector(0.f, 0.f, TextHeight * 0.5f + Padding);
	const FRotator FacingViewer = (View - LabelLocation).Rotation();

	Visual.Label->SetText(FText::FromString(MeasureMath::FormatLength(Span.LengthCm())));
	Visual.Label->SetWorldSize(TextHeight);
	Visual.Label->SetWorldLocationAndRotation(LabelLocation, FacingViewer);

	const FVector TextSize = Visual.Label->GetTextLocalSize();
	const FVector PlateSize(PlateDepthCm, TextSize.Y + Padding * 2.f, TextHeight + Padding * 2.f);
	Visual.LabelPlate->SetWorldLocationAndRotation(LabelLocation - FacingViewer.Vector() * PlateBehindTextCm, FacingViewer);
	Visual.LabelPlate->SetWorldScale3D(PlateSize / BasicShapeSizeCm);
}

void UMeasureToolComponent::PlaceSegment(UStaticMeshComponent* Segment, const FVector& From, const FVector& To, float ThicknessCm)
{
	const FVector Delta = To - From;
	const float Length = Delta.Size();
	if (Length < KINDA_SMALL_NUMBER)
	{
		Segment->SetWorldScale3D(FVector::ZeroVector);
		return;
	}
	const float Width = ThicknessCm / BasicShapeSizeCm;
	Segment->SetWorldLocationAndRotation((From + To) * 0.5f, FRotationMatrix::MakeFromZ(Delta / Length).Rotator());
	Segment->SetWorldScale3D(FVector(Width, Width, Length / BasicShapeSizeCm));
}

void UMeasureToolComponent::PlaceDot(UStaticMeshComponent* Dot, const FVector& Location, float DiameterCm)
{
	Dot->SetWorldLocation(Location);
	Dot->SetWorldScale3D(FVector(DiameterCm / BasicShapeSizeCm));
}
