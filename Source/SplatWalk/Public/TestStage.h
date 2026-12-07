#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TestStage.generated.h"

class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class SPLATWALK_API ATestStage : public AActor
{
	GENERATED_BODY()

public:
	ATestStage();

private:
	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;

	int32 BlockCount = 0;

	UStaticMeshComponent* AddBlock(const FVector& Center, const FVector& SizeCm);
	void AddLights();
};
