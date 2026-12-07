#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SplatWalkGameMode.generated.h"

UCLASS()
class SPLATWALK_API ASplatWalkGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASplatWalkGameMode();

	virtual void StartPlay() override;

private:
	void ScheduleAutoCapture();
	void AddDemoMeasurements();
};
