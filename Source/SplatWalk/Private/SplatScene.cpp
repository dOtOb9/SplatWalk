#include "SplatScene.h"

#include "Engine/World.h"
#include "LCC2Actor.h"
#include "LCCActor.h"
#include "LCCComponentBase.h"
#include "Misc/Paths.h"
#include "PlyActor.h"
#include "SogActor.h"
#include "SpzActor.h"

DEFINE_LOG_CATEGORY_STATIC(LogSplatScene, Log, All);

namespace
{
	UClass* ActorClassForExtension(const FString& Extension)
	{
		if (Extension == TEXT("ply")) return APlyActor::StaticClass();
		if (Extension == TEXT("spz")) return ASpzActor::StaticClass();
		if (Extension == TEXT("sog")) return ASogActor::StaticClass();
		if (Extension == TEXT("lcc")) return ALCCActor::StaticClass();
		if (Extension == TEXT("lcc2")) return ALCC2Actor::StaticClass();
		return nullptr;
	}
}

ALCCActorBase* SplatScene::SpawnFromFile(UWorld* World, const FString& Path)
{
	UClass* ActorClass = ActorClassForExtension(FPaths::GetExtension(Path).ToLower());
	if (!ActorClass)
	{
		UE_LOG(LogSplatScene, Error, TEXT("Unsupported splat file: %s"), *Path);
		return nullptr;
	}
	if (!FPaths::FileExists(Path))
	{
		UE_LOG(LogSplatScene, Error, TEXT("Splat file not found: %s"), *Path);
		return nullptr;
	}
	ALCCActorBase* Actor = World->SpawnActorDeferred<ALCCActorBase>(ActorClass, FTransform::Identity);
	if (Actor->LCCComponent)
	{
		Actor->LCCComponent->bEnableCollision = true;
	}
	Actor->FinishSpawning(FTransform::Identity);
	Actor->Load(Path);
	UE_LOG(LogSplatScene, Log, TEXT("Loading %s with %s"), *Path, *ActorClass->GetName());
	return Actor;
}
