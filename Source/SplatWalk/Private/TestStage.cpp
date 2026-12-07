#include "TestStage.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float CubeMeshSizeCm = 100.f;
	constexpr float FloorHalfExtentCm = 2000.f;
	constexpr float FloorThicknessCm = 10.f;
	constexpr float StairStepRiseCm = 15.f;
	constexpr float StairStepRunCm = 30.f;
	constexpr int32 StairStepCount = 8;
}

ATestStage::ATestStage()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	CubeMesh = Cube.Object;

	AddBlock(FVector(0.f, 0.f, -FloorThicknessCm / 2.f), FVector(FloorHalfExtentCm * 2.f, FloorHalfExtentCm * 2.f, FloorThicknessCm));
	AddBlock(FVector(300.f, 0.f, 50.f), FVector(100.f, 100.f, 100.f));
	AddBlock(FVector(0.f, 500.f, 150.f), FVector(1000.f, 20.f, 300.f));

	for (int32 Step = 0; Step < StairStepCount; ++Step)
	{
		const float Height = StairStepRiseCm * (Step + 1);
		AddBlock(FVector(-300.f - StairStepRunCm * Step, 0.f, Height / 2.f), FVector(StairStepRunCm, 200.f, Height));
	}
	const float LandingHeight = StairStepRiseCm * StairStepCount;
	AddBlock(FVector(-300.f - StairStepRunCm * StairStepCount - 150.f, 0.f, LandingHeight / 2.f), FVector(300.f, 200.f, LandingHeight));

	AddLights();
}

UStaticMeshComponent* ATestStage::AddBlock(const FVector& Center, const FVector& SizeCm)
{
	UStaticMeshComponent* Block = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Block%d"), BlockCount++));
	Block->SetupAttachment(RootComponent);
	Block->SetStaticMesh(CubeMesh);
	Block->SetRelativeLocation(Center);
	Block->SetRelativeScale3D(SizeCm / CubeMeshSizeCm);
	Block->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	return Block;
}

void ATestStage::AddLights()
{
	UDirectionalLightComponent* Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(RootComponent);
	Sun->SetRelativeRotation(FRotator(-50.f, 30.f, 0.f));
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetIntensity(6.f);

	UDirectionalLightComponent* Fill = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Fill"));
	Fill->SetupAttachment(RootComponent);
	Fill->SetRelativeRotation(FRotator(-30.f, 210.f, 0.f));
	Fill->SetMobility(EComponentMobility::Movable);
	Fill->SetIntensity(2.f);
	Fill->SetCastShadows(false);
}
