#include "SplatWalkGameMode.h"

#include "Engine/World.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "LCCActorBase.h"
#include "MeasureToolComponent.h"
#include "SplatScene.h"
#include "SplatWalkPawn.h"
#include "TestStage.h"

ASplatWalkGameMode::ASplatWalkGameMode()
{
	DefaultPawnClass = ASplatWalkPawn::StaticClass();
}

void ASplatWalkGameMode::StartPlay()
{
	FString SplatPath;
	if (FParse::Value(FCommandLine::Get(), TEXT("SplatFile="), SplatPath))
	{
		SplatScene::SpawnFromFile(GetWorld(), SplatPath);
	}
	else
	{
		GetWorld()->SpawnActor<ATestStage>();
	}
	Super::StartPlay();
	AddDemoMeasurements();
	ScheduleAutoCapture();
}

void ASplatWalkGameMode::ScheduleAutoCapture()
{
	FString ShotName;
	if (!FParse::Value(FCommandLine::Get(), TEXT("AutoCapture="), ShotName))
	{
		return;
	}
	float CaptureDelaySeconds = 3.f;
	FParse::Value(FCommandLine::Get(), TEXT("AutoCaptureDelay="), CaptureDelaySeconds);
	const float QuitDelaySeconds = CaptureDelaySeconds + 2.f;
	FTimerHandle CaptureTimer;
	GetWorldTimerManager().SetTimer(CaptureTimer, [this, ShotName]()
	{
		if (APawn* Pawn = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr)
		{
			const FVector From = Pawn->GetActorLocation() + FVector(0, 0, 500);
			const FVector To = From - FVector(0, 0, 5000);
			for (const ECollisionChannel Channel : { ECC_Visibility, ECC_Camera, ECC_WorldStatic, ECC_Pawn })
			{
				FHitResult Hit;
				const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, From, To, Channel);
				UE_LOG(LogTemp, Display, TEXT("GroundProbe channel=%d hit=%d z=%.1f comp=%s"), (int32)Channel, bHit, Hit.ImpactPoint.Z, Hit.GetComponent() ? *Hit.GetComponent()->GetName() : TEXT("none"));
			}
			UE_LOG(LogTemp, Display, TEXT("PawnAt %s"), *Pawn->GetActorLocation().ToString());
		}
		for (TActorIterator<ALCCActorBase> It(GetWorld()); It; ++It)
		{
			const FBox Bounds = It->GetComponentsBoundingBox(true);
			UE_LOG(LogTemp, Display, TEXT("SplatBounds %s min=%s max=%s actor=%s"), *It->GetName(), *Bounds.Min.ToString(), *Bounds.Max.ToString(), *It->GetActorLocation().ToString());
		}
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("AutoCapture") / ShotName + TEXT(".png"), false, false);
	}, CaptureDelaySeconds, false);
	FTimerHandle QuitTimer;
	GetWorldTimerManager().SetTimer(QuitTimer, [this]()
	{
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
	}, QuitDelaySeconds, false);
}

void ASplatWalkGameMode::AddDemoMeasurements()
{
	if (!FParse::Param(FCommandLine::Get(), TEXT("MeasureDemo")))
	{
		return;
	}
	const ASplatWalkPawn* Pawn = Cast<ASplatWalkPawn>(GetWorld()->GetFirstPlayerController()->GetPawn());
	if (!Pawn)
	{
		return;
	}
	Pawn->GetMeasureTool()->AddSpan(FMeasureSpan{ FVector(250.f, -50.f, 100.f), FVector(250.f, 50.f, 100.f) });
	Pawn->GetMeasureTool()->AddSpan(FMeasureSpan{ FVector(350.f, 50.f, 0.f), FVector(350.f, 50.f, 100.f) });
	Pawn->GetMeasureTool()->AddSpan(FMeasureSpan{ FVector(200.f, 480.f, 20.f), FVector(800.f, 480.f, 20.f) });
}
