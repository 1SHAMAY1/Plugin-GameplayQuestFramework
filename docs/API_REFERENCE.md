# GameplayQuestFramework — C++ & Blueprint API Reference

> Part of the nested documentation for **GameplayQuestFramework**: [README](../README.md) · [User Guide](USER_GUIDE.md) · [Architecture](ARCHITECTURE.md)

## Complete C++ & Blueprint API Reference

> Verified directly from `Source/**/Public/*.h`. Every signature, access flag, and description below matches the actual header declarations.

### `UGameplayObjectiveDefinition` (`Source/GameplayQuestFramework/Public/GameplayObjectiveDefinition.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `FGameplayTag GetEventChannelTag() const` | BP Native Event | Primary event channel this objective subscribes to on the zero-tick event bus. |
| `bool MatchesEvent(const FGameplayQuestEventPayload& Payload) const` | BP Native Event | Evaluates whether an incoming event payload matches this objective's criteria. |
| `int32 EvaluateProgressYield(const FGameplayQuestEventPayload& Payload) const` | BP Native Event | Evaluates how much progress an incoming event yields (default is Payload.Quantity). |

### `UGameplayQuestDataSubsystem` (`Source/GameplayQuestFramework/Public/GameplayQuestDataSubsystem.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `void RegisterQuestDefinition(const FGameplayTag& QuestTag, UGameplayQuestDefinition* QuestAsset)` | BP Callable | Register a Quest Definition asset under its primary identifier tag. |
| `UGameplayQuestDefinition* GetQuestDefinition(const FGameplayTag& QuestTag) const` | BP Pure | Resolve a Quest Definition asset by its primary tag in O(1). |
| `void ScanAndRegisterAllQuests()` | BP Callable | Scan and register all quest definitions from asset registry. |
| `void CachePlayerQuestsForTravel(const FGuid& PlayerGuid, const TArray<uint8>& SerializedBuffer)` | BP Callable | Stashes active quest states into the GameInstance travel cache before a level change. Keyed by PlayerGuid (or controller unique net ID) to support coop and dedicated servers. |
| `bool RestorePlayerQuestsFromTravel(const FGuid& PlayerGuid, TArray<uint8>& OutSerializedBuffer)` | BP Callable | Restores and removes active quest states from the travel cache upon landing in a new world. Returns true if cached data was found and restored. |
| `bool HasTravelCacheForPlayer(const FGuid& PlayerGuid) const` | BP Pure | Checks whether there is active cached travel data for a player. |
| `void InvalidateTravelCache(const FGuid& PlayerGuid)` | BP Callable | Clears travel cache for a single player. |
| `void InvalidateAllTravelCaches()` | BP Callable | Clears all travel caches across all players. |

### `UGameplayQuestDefinition` (`Source/GameplayQuestFramework/Public/GameplayQuestDefinition.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `bool CanAcceptQuest(const FGameplayTagContainer& PlayerContextTags) const` | BP Callable | Checks whether a player carrying a set of tags meets the prerequisite query to accept this quest. |
| `void GetObjectivesForStage(int32 StageIndex, TArray<UGameplayObjectiveDefinition*>& OutObjectives) const` | BP Callable | Retrieves the active objectives for a given stage index. |

### `UGameplayQuestEventSubsystem` (`Source/GameplayQuestFramework/Public/GameplayQuestEventSubsystem.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `void SetWorldZoneTag(const FGameplayTag& InZoneTag)` | BP Callable | Set or override the zone tag stamped onto events generated within this world. |
| `FGameplayTag GetWorldZoneTag() const` | BP Pure | Returns current world zone tag. |
| `void RegisterEventListener(const FGameplayTag& EventTag, UGameplayQuestManagerComponent* Listener)` | BP Callable | Subscribe a Quest Manager to receive notifications for a specific event tag. |
| `void UnregisterEventListener(const FGameplayTag& EventTag, UGameplayQuestManagerComponent* Listener)` | BP Callable | Unsubscribe a Quest Manager from a specific event tag. |
| `void UnregisterAllForListener(UGameplayQuestManagerComponent* Listener)` | BP Callable | Remove a Quest Manager from all event channels (called on quest manager destroy/deactivation). |
| `void BroadcastQuestEvent(UPARAM(ref) FGameplayQuestEventPayload& Payload)` | BP Callable | Dispatches an event payload to all interested listeners matching the payload's EventTag. |

### `UGameplayQuestFunctionLibrary` (`Source/GameplayQuestFramework/Public/GameplayQuestFunctionLibrary.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `static UGameplayQuestManagerComponent* GetQuestManager(const AActor* TargetActor)` | BP Pure | Resolves the UGameplayQuestManagerComponent for a target actor. Queries IGameplayQuestManagerInterface first ($O(1)$), then checks Controller/PlayerState if TargetActor is a Pawn, and finally falls back to FindComponentByClass. |
| `static void BroadcastKillEvent(const UObject* WorldContextObject, AActor* Killer, AActor* Victim, FGameplayTag VictimTag)` | BP Callable | Broadcast a Kill event across the quest system. |
| `static void BroadcastCollectEvent(const UObject* WorldContextObject, AActor* Collector, FGameplayTag ItemTag, int32 Quantity = 1)` | BP Callable | Broadcast an Item Collect event across the quest system. |
| `static void BroadcastInteractEvent(const UObject* WorldContextObject, AActor* Interactor, AActor* TargetActor, FGameplayTag InteractTag)` | BP Callable | Broadcast an Interaction event across the quest system. |
| `static void BroadcastAreaReachedEvent(const UObject* WorldContextObject, AActor* InstigatorPawn, FGameplayTag AreaTag)` | BP Callable | Broadcast an Area Reached event across the quest system. |
| `static void BroadcastQuestEvent(const UObject* WorldContextObject, const FGameplayQuestEventPayload& Payload)` | BP Callable | Generic event broadcaster taking an extensible FGameplayQuestEventPayload. |
| `static FGameplayTag GetQuestStatus(const AActor* TargetActor, FGameplayTag QuestTag)` | BP Pure | Query the lifecycle status tag of a quest for an actor. |
| `static bool HasQuestStatus(const AActor* TargetActor, FGameplayTag QuestTag, FGameplayTag StatusTag)` | BP Pure | Returns true if the actor's quest status matches or descends from the specified status tag. |

### `UGameplayQuestManagerComponent` (`Source/GameplayQuestFramework/Public/GameplayQuestManagerComponent.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `bool AcceptQuest(UGameplayQuestDefinition* QuestDefinition)` | BP Callable, Authority Only | Server-authoritative request to accept a quest. |
| `bool AdvanceObjectiveProgress(const FGameplayTag& QuestTag, const FGameplayTag& ObjectiveTag, int32 ProgressAmount)` | BP Callable, Authority Only | Server-authoritative request to advance objective progress directly. |
| `bool CompleteQuest(const FGameplayTag& QuestTag)` | BP Callable, Authority Only | Server-authoritative request to complete an active quest and grant rewards. |
| `bool FailQuest(const FGameplayTag& QuestTag, const FGameplayTag& FailureReasonTag)` | BP Callable, Authority Only | Server-authoritative request to fail an active quest. |
| `bool AbandonQuest(const FGameplayTag& QuestTag)` | BP Callable, Authority Only | Server-authoritative request to abandon an active quest. |
| `virtual FGameplayTag GetQuestStatus(const FGameplayTag& QuestTag) const` | BP Pure | Returns current lifecycle status tag of a given quest (e.g. Quest.Status.Active, Completed, NotStarted). |
| `virtual bool HasQuestStatus(const FGameplayTag& QuestTag, const FGameplayTag& StatusTag) const` | BP Pure | Checks whether the quest currently matches a specific status tag or parent status tag. |
| `bool IsQuestCompleted(const FGameplayTag& QuestTag) const` | BP Pure | Returns true if the quest has completed. |
| `bool IsQuestFailed(const FGameplayTag& QuestTag) const` | BP Pure | Returns true if the quest has failed. |
| `bool IsQuestActive(const FGameplayTag& QuestTag) const` | BP Pure | Returns true if the quest is actively in progress. |
| `virtual void OnRep_CompletedQuestTags(const FGameplayTagContainer& OldTags)` | C++ / UObject | — |
| `virtual void OnRep_FailedQuestTags(const FGameplayTagContainer& OldTags)` | C++ / UObject | — |
| `void PrepareForTravel(const FGuid& PlayerGuid)` | BP Callable | Prepares and caches active quest data into GameInstance data subsystem before level travel. |
| `bool HydrateFromTravelCache(const FGuid& PlayerGuid)` | BP Callable | Hydrates active quest data from GameInstance data subsystem upon arriving in new world. |
| `FGameplayQuestSaveData ExportSaveData(const FGuid& CharacterGuid) const` | BP Pure | Exports all active, completed, and failed quests into a POD save data struct. |
| `bool ImportSaveData(const FGameplayQuestSaveData& InSaveData)` | BP Callable | Hydrates the entire quest manager from a POD save data struct. |
| `void RegisterRuntimeQuestDefinition(UGameplayQuestDefinition* QuestDef)` | BP Callable | Registers an active in-memory quest definition (used by runtime systems or tests). |

### `UGameplayQuestReward` (`Source/GameplayQuestFramework/Public/GameplayQuestReward.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `void GrantReward(AActor* Recipient)` | BP Native Event | Grants the reward to the recipient actor (PlayerState/Pawn/Controller). |

### `AGameplayQuestTriggerVolume` (`Source/GameplayQuestFramework/Public/GameplayQuestTriggerVolume.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `UShapeComponent* GetCollisionShape() const` | BP Pure | Returns the active collision shape component. |
| `bool TriggerForActor(AActor* OverlappingActor)` | BP Callable | Manually trigger this volume with a specific overlapping actor. |
| `void ResetTriggerState()` | BP Callable | Resets trigger history so actors can trigger it again. |
| `virtual void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)` | C++ / UObject | — |

### `IGameplayQuestGiverInterface` (`Source/GameplayQuestFramework/Public/Interfaces/IGameplayQuestGiverInterface.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `void GetOfferedQuests(const AActor* Interactor, TArray<FGameplayTag>& OutQuests) const` | BP Native Event | Returns all quest tags offered by this giver to the specified interactor. |
| `FGameplayTag GetQuestGiverStateTag(const AActor* Interactor) const` | BP Native Event | Returns current visual marker/dialogue state tag (e.g. Quest.Giver.State.Available, InProgress, ReadyToTurnIn). |

### `IGameplayQuestInteractable` (`Source/GameplayQuestFramework/Public/Interfaces/IGameplayQuestInteractable.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `FGameplayTag GetInteractableTag() const` | BP Native Event | Returns the interaction tag identifying this actor (e.g. Quest.Target.Interact.OldChest). |
| `bool CanInteract(const AActor* Interactor) const` | BP Native Event | Returns true if the Interactor is allowed to interact with this target. |
| `void OnQuestInteraction(AActor* Interactor)` | BP Native Event | Called when interaction with this target occurs. |

### `IGameplayQuestManagerInterface` (`Source/GameplayQuestFramework/Public/Interfaces/IGameplayQuestManagerInterface.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `UGameplayQuestManagerComponent* GetQuestManagerComponent() const` | BP Native Event | Get the Quest Manager component associated with this actor. |

### `IGameplayQuestPartyProvider` (`Source/GameplayQuestFramework/Public/Interfaces/IGameplayQuestPartyProvider.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `FGuid GetPartyId(const AActor* PartyMember) const` | BP Native Event | Returns the unique identifier of the party that this actor belongs to, or invalid GUID if solo. |
| `void GetPartyMembers(const AActor* Requester, TArray<AActor*>& OutMembers) const` | BP Native Event | Fills OutMembers with all active actors currently in the same party as Requester. |
| `bool AreInSameParty(const AActor* ActorA, const AActor* ActorB) const` | BP Native Event | Returns true if ActorA and ActorB belong to the same active party. |
| `FGameplayTag GetMemberZoneTag(const AActor* PartyMember) const` | BP Native Event | Returns the current zone scope tag of a party member for cross-world co-op isolation. |

### `UCompositeObjectiveDefinition` (`Source/GameplayQuestFramework/Public/Objectives/CompositeObjectiveDefinition.h`)

| Function Signature | Access | Purpose |
| :--- | :---: | :--- |
| `bool EvaluateCompleted(const TSet<FGameplayTag>& CompletedObjectiveTags) const` | BP Callable | Evaluates if composite condition is satisfied based on an external completed tags lookup. |
