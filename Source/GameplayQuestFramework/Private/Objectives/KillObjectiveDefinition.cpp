// Copyright (c) 2026 Shankharaj Datta. All Rights Reserved. Licensed under the MIT License.

#include "Objectives/KillObjectiveDefinition.h"
#include "GameplayQuestTags.h"

UKillObjectiveDefinition::UKillObjectiveDefinition(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

FGameplayTag UKillObjectiveDefinition::GetEventChannelTag_Implementation() const
{
	return GameplayQuestTags::TAG_Quest_Event_Kill.GetTag();
}

bool UKillObjectiveDefinition::MatchesEvent_Implementation(const FGameplayQuestEventPayload& Payload) const
{
	if (!Super::MatchesEvent_Implementation(Payload))
	{
		return false;
	}

	if (TargetTag.IsValid())
	{
		bool bFoundTag = Payload.HasContextTag(TargetTag);
		if (!bFoundTag && Payload.TargetActor)
		{
			bFoundTag = Payload.TargetActor->ActorHasTag(TargetTag.GetTagName());
		}

		if (!bFoundTag)
		{
			return false;
		}
	}

	if (TargetActorClass && Payload.TargetActor)
	{
		if (!Payload.TargetActor->IsA(TargetActorClass))
		{
			return false;
		}
	}

	if (!ContextQuery.IsEmpty() && !Payload.MatchesTagQuery(ContextQuery))
	{
		return false;
	}

	return true;
}
