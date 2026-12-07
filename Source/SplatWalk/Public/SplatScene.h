#pragma once

#include "CoreMinimal.h"

class ALCCActorBase;
class UWorld;

namespace SplatScene
{
	SPLATWALK_API ALCCActorBase* SpawnFromFile(UWorld* World, const FString& Path);
}
