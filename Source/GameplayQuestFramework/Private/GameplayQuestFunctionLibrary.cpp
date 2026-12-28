// Copyright (c) 2026 Shankharaj Datta. All Rights Reserved. Licensed under the MIT License.

#include "GameplayQuestFunctionLibrary.h"
#include "GameplayQuestManagerComponent.h"
#include "GameplayQuestEventSubsystem.h"
#include "Interfaces/IGameplayQuestManagerInterface.h"
#include "GameplayQuestTags.h"
#include "GameplayQuestModule.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerState.h"
#include "Engine/World.h"
#include "Engine/Engine.h"

UGameplayQuestManagerComponent* UGameplayQuestFunctionLibrary::GetQuestManager(const AActor* TargetActor)
{
	if (!TargetActor)
	{
		return nullptr;
	}

	if (TargetActor->Implements<UGameplayQuestManagerInterface>())
	{
		if (UGameplayQuestManagerComponent* Comp = IGameplayQuestManagerInterface::Execute_GetQuestManagerComponent(TargetActor))
		{
			return Comp;
		}
	}

	if (UGameplayQuestManagerComponent* DirectComp = TargetActor->FindComponentByClass<UGameplayQuestManagerComponent>())
	{
		return DirectComp;
	}

	if (const APawn* Pawn = Cast<APawn>(TargetActor))
	{
		if (const APlayerState* PS = Pawn->GetPlayerState())
		{
			if (PS->Implements<UGameplayQuestManagerInterface>())
			{
				if (UGameplayQuestManagerComponent* Comp = IGameplayQuestManagerInterface::Execute_GetQuestManagerComponent(PS))
				{
					return Comp;
				}
			}
			if (UGameplayQuestManagerComponent* Comp = PS->FindComponentByClass<UGameplayQuestManagerComponent>())
			{
				return Comp;
			}
		}

		if (const AController* Controller = Pawn->GetController())
		{
			if (Controller->Implements<UGameplayQuestManagerInterface>())
			{
				if (UGameplayQuestManagerComponent* Comp = IGameplayQuestManagerInterface::Execute_GetQuestManagerComponent(Controller))
				{
					return Comp;
				}
			}
			if (UGameplayQuestManagerComponent* Comp = Controller->FindComponentByClass<UGameplayQuestManagerComponent>())
			{
				return Comp;
			}
		}
	}

	if (const AController* Controller = Cast<AController>(TargetActor))
	{
		if (const APlayerState* PS = Controller->PlayerState)
		{
			if (PS->Implements<UGameplayQuestManagerInterface>())
			{
				if (UGameplayQuestManagerComponent* Comp = IGameplayQuestManagerInterface::Execute_GetQuestManagerComponent(PS))
				{
					return Comp;
				}
			}
			if (UGameplayQuestManagerComponent* Comp = PS->FindComponentByClass<UGameplayQuestManagerComponent>())
			{
				return Comp;
			}
		}
	}

	return nullptr;
}

void UGameplayQuestFunctionLibrary::BroadcastKillEvent(
	const UObject* WorldContextObject,
	AActor* Killer,
	AActor* Victim,
	FGameplayTag VictimTag)
{
	FGameplayQuestEventPayload Payload(GameplayQuestTags::TAG_Quest_Event_Kill.GetTag(), Killer, 1);
	Payload.TargetActor = Victim;
	if (VictimTag.IsValid())
	{
		Payload.ContextTags.AddTag(VictimTag);
	}
	BroadcastQuestEvent(WorldContextObject, Payload);
}

void UGameplayQuestFunctionLibrary::BroadcastCollectEvent(
	const UObject* WorldContextObject,
	AActor* Collector,
	FGameplayTag ItemTag,
	int32 Quantity)
{
	FGameplayQuestEventPayload Payload(GameplayQuestTags::TAG_Quest_Event_Collect.GetTag(), Collector, Quantity);
	if (ItemTag.IsValid())
	{
		Payload.ContextTags.AddTag(ItemTag);
	}
	BroadcastQuestEvent(WorldContextObject, Payload);
}

void UGameplayQuestFunctionLibrary::BroadcastInteractEvent(
	const UObject* WorldContextObject,
	AActor* Interactor,
	AActor* TargetActor,
	FGameplayTag InteractTag)
{
	FGameplayQuestEventPayload Payload(GameplayQuestTags::TAG_Quest_Event_Interact.GetTag(), Interactor, 1);
	Payload.TargetActor = TargetActor;
	if (InteractTag.IsValid())
	{
		Payload.ContextTags.AddTag(InteractTag);
	}
	BroadcastQuestEvent(WorldContextObject, Payload);
}

void UGameplayQuestFunctionLibrary::BroadcastAreaReachedEvent(
	const UObject* WorldContextObject,
	AActor* InstigatorPawn,
	FGameplayTag AreaTag)
{
	FGameplayQuestEventPayload Payload(GameplayQuestTags::TAG_Quest_Event_ReachArea.GetTag(), InstigatorPawn, 1);
	if (AreaTag.IsValid())
	{
		Payload.ContextTags.AddTag(AreaTag);
	}
	BroadcastQuestEvent(WorldContextObject, Payload);
}

void UGameplayQuestFunctionLibrary::BroadcastQuestEvent(
	const UObject* WorldContextObject,
	const FGameplayQuestEventPayload& Payload)
{
	if (!WorldContextObject)
	{
		return;
	}

	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!World)
	{
		return;
	}

	if (UGameplayQuestEventSubsystem* EventSubsystem = World->GetSubsystem<UGameplayQuestEventSubsystem>())
	{
		FGameplayQuestEventPayload MutablePayload = Payload;
		EventSubsystem->BroadcastQuestEvent(MutablePayload);
	}

	if (Payload.Instigator)
	{
		if (UGameplayQuestManagerComponent* Manager = GetQuestManager(Payload.Instigator))
		{
			Manager->ProcessQuestEvent(Payload);
		}
	}
}

FGameplayTag UGameplayQuestFunctionLibrary::GetQuestStatus(const AActor* TargetActor, FGameplayTag QuestTag)
{
	if (const UGameplayQuestManagerComponent* Manager = GetQuestManager(TargetActor))
	{
		return Manager->GetQuestStatus(QuestTag);
	}
	return GameplayQuestTags::TAG_Quest_Status_NotStarted.GetTag();
}

bool UGameplayQuestFunctionLibrary::HasQuestStatus(const AActor* TargetActor, FGameplayTag QuestTag, FGameplayTag StatusTag)
{
	if (const UGameplayQuestManagerComponent* Manager = GetQuestManager(TargetActor))
	{
		return Manager->HasQuestStatus(QuestTag, StatusTag);
	}
	return StatusTag == GameplayQuestTags::TAG_Quest_Status_NotStarted.GetTag();
}
