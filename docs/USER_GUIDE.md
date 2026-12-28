# Gameplay Quest Framework — Complete User Guide

Welcome to the **Gameplay Quest Framework** user guide. This document provides step-by-step instructions for game designers and C++/Blueprint programmers to create quests, track objectives, handle multiplayer co-op, persist player progress, and debug live gameplay in Unreal Engine 5.

---

## Table of Contents

1. [Quick Start: Setting Up the Quest Manager](#1-quick-start-setting-up-the-quest-manager)
2. [Authoring Your First Quest (Primary Data Asset)](#2-authoring-your-first-quest-primary-data-asset)
3. [Configuring Modular Objectives](#3-configuring-modular-objectives)
   - [Kill Objective](#kill-objective)
   - [Collect Objective](#collect-objective)
   - [Interact Objective](#interact-objective)
   - [Reach Area Objective](#reach-area-objective)
   - [Timer Objective](#timer-objective)
   - [Composite Objective (AND / OR Groups)](#composite-objective-and--or-groups)
4. [Broadcasting World Events](#4-broadcasting-world-events)
5. [Setting Up Quest Giver NPCs & Mission Boards](#5-setting-up-quest-giver-npcs--mission-boards)
6. [Multiplayer Co-Op & Party Sharing Policies](#6-multiplayer-co-op--party-sharing-policies)
7. [Cross-World & Level Travel Persistence](#7-cross-world--level-travel-persistence)
8. [Dual Persistence Engine (Local SaveGame & Cloud DB JSON)](#8-dual-persistence-engine-local-savegame--cloud-db-json)
9. [Developer Console Commands & Slate Debugger HUD](#9-developer-console-commands--slate-debugger-hud)
10. [Troubleshooting & FAQ](#10-troubleshooting--faq)

---

## 1. Quick Start: Setting Up the Quest Manager

To enable an actor (e.g. Player Character, Player Controller, or Player State) to participate in quests:

1. Open your Player Blueprint (or C++ class, e.g. `BP_HeroCharacter` or `BP_PlayerController`).
2. In the **Components** panel, click **Add** and select **Gameplay Quest Manager Component** (`UGameplayQuestManagerComponent`).
3. (Optional but recommended) In the Blueprint's **Class Settings**, add the **Gameplay Quest Manager Interface** (`IGameplayQuestManagerInterface`) and implement `GetQuestManagerComponent` returning your added component. This provides instant $O(1)$ lookup for all system queries.

```
[ Player Controller / Character Blueprint ]
  ├── Add Component: UGameplayQuestManagerComponent
  └── Implement Interface: IGameplayQuestManagerInterface -> returns ManagerComponent
```

---

## 2. Authoring Your First Quest (Primary Data Asset)

Quests in `GameplayQuestFramework` are authored as lightweight, version-controlled **Primary Data Assets**:

1. In the Content Browser, right-click and select **Miscellaneous -> Data Asset**.
2. Select **GameplayQuestDefinition** as the asset class and name it (e.g. `DA_Quest_DefeatGoblins`).
3. Open the asset and configure its properties:
   - **Quest Tag**: Unique identifier (e.g. `Quest.Side.GoblinsInTheWoods`).
   - **Quest Title & Description**: Display text for your UI journal.
   - **Progression Flow Tag**:
     - `Quest.Progression.Sequential`: Stages unlock one by one.
     - `Quest.Progression.Concurrent`: All stages run concurrently.
   - **Stages Array**: Add stage items containing one or more inline objectives.
   - **Prerequisites Tag Query**: Optional `FGameplayTagQuery` checking player tags before allowing quest start.
   - **Sharing Policy**: Choose how party members share progress (`SoloOnly`, `PartyUniform`, `PartyProximity`, or `WorldShared`).

---

## 3. Configuring Modular Objectives

Objectives are instanced directly inside the `Objectives` array of a Quest Stage. Click the **+** button on `Objectives` and select the desired objective type:

### Kill Objective (`UKillObjectiveDefinition`)
- **Target Tag**: GameplayTag identifying the enemy class (e.g. `Target.Enemy.Goblin`).
- **Required Count**: Number of enemies to eliminate (e.g. `5`).

### Collect Objective (`UCollectObjectiveDefinition`)
- **Item Tag**: GameplayTag representing the item (e.g. `Item.Quest.Relic`).
- **Required Count**: Quantity needed (e.g. `3`).
- **bConsumeOnComplete**: If true, items are removed upon quest turn-in.

### Interact Objective (`UInteractObjectiveDefinition`)
- **Interactable Tag**: Tag identifying the target object (e.g. `Quest.Target.Interact.AncientChest`).
- **Required Count**: Usually `1`.

### Reach Area Objective (`UReachAreaObjectiveDefinition`)
- **Area Tag**: Tag matching an in-world `AGameplayQuestTriggerVolume` (e.g. `Zone.Dungeon.BossChamber`).

### Timer Objective (`UTimerObjectiveDefinition`)
- **Duration**: Countdown in seconds.
- **bFailOnExpire**: If true, failing to complete other stage objectives before timeout marks the quest as `Failed.Timeout`.

### Composite Objective (`UCompositeObjectiveDefinition`)
- Allows combining multiple sub-objectives with **AND** (all must complete) or **OR** (completing any branch completes the objective).

---

## 4. Broadcasting World Events

Broadcasting events in your game does **not** require referencing the Quest Manager or character classes. Broadcasters simply call the static `UGameplayQuestFunctionLibrary`:

### In Blueprints:
- **On Enemy Defeated**: Call `BroadcastKillEvent(WorldContext, KillerActor, VictimActor, EnemyTag)`.
- **On Item Picked Up**: Call `BroadcastCollectEvent(WorldContext, CollectorActor, ItemTag, Quantity)`.
- **On Interaction**: Call `BroadcastInteractEvent(WorldContext, InteractorActor, TargetActor, InteractTag)`.
- **On Area Entered**: Call `BroadcastAreaReachedEvent(WorldContext, Pawn, AreaTag)`.

### In C++:
```cpp
#include "GameplayQuestFunctionLibrary.h"

// Enemy death trigger
UGameplayQuestFunctionLibrary::BroadcastKillEvent(this, KillerPawn, VictimActor, FGameplayTag::RequestGameplayTag("Target.Enemy.Goblin"));

// Item pickup trigger
UGameplayQuestFunctionLibrary::BroadcastCollectEvent(this, CollectorPawn, FGameplayTag::RequestGameplayTag("Item.Quest.Relic"), 1);
```

---

## 5. Setting Up Quest Giver NPCs & Mission Boards

1. Add a **Gameplay Quest Giver Component** (`UGameplayQuestGiverComponent`) to your NPC or Mission Board Blueprint.
2. In the Details panel, populate **Offered Quests** with your quest tags (e.g. `Quest.Main.Awakening`).
3. When the player talks to the NPC:
   - Call `UGameplayQuestGiverComponent::InteractWithGiver(PlayerActor)` or `OfferQuestsToInteractor(PlayerActor)`.
   - The component automatically checks prerequisites and assigns available quests to the player's Quest Manager.

---

## 6. Multiplayer Co-Op & Party Sharing Policies

The framework features built-in co-op policies configured per quest:

- **Solo Only (`Quest.Policy.Sharing.SoloOnly`)**: Only the player performing the action gets objective progress.
- **Party Uniform (`Quest.Policy.Sharing.PartyUniform`)**: When any member in the party scores a kill or collect, all members in the party receive progress regardless of distance.
- **Party Proximity (`Quest.Policy.Sharing.PartyProximity`)**: Party members within `DefaultPartyShareRadius` (default: 5000 cm) receive credit.
- **World Shared (`Quest.Policy.Sharing.WorldShared`)**: Any player in the same world / map instance shares progress (ideal for MMO world bosses and public events).

Party membership is decoupled through `IGameplayQuestPartyProvider`, which can be implemented by your `GameState` or `PartySubsystem`.

---

## 7. Cross-World & Level Travel Persistence

In multi-level or open-world games:
1. When a player transitions levels (via `OpenLevel` or Server Travel), the player actor and components are destroyed by Unreal Engine.
2. The `UGameplayQuestDataSubsystem` (`UGameInstanceSubsystem`) automatically preserves active quest states and elapsed timers across the transition.
3. Upon arriving in the new world, the player's new `UGameplayQuestManagerComponent` automatically restores the quest portfolio in $O(1)$ time during `BeginPlay`.

---

## 8. Dual Persistence Engine (Local SaveGame & Cloud DB JSON)

### Binary SaveGame Serialization (Local / Dedicated Server Migration)
```cpp
TArray<uint8> SaveBuffer;
QuestManager->ExportSaveData(PlayerGuid).ExportToBinary(SaveBuffer);

// Hydrate into another manager:
FGameplayQuestSaveData RestoredData;
RestoredData.ImportFromBinary(SaveBuffer);
QuestManager->ImportSaveData(RestoredData);
```

### JSON Serialization (Cloud / MMORPG Databases)
```cpp
FString JsonString;
QuestManager->ExportSaveData(PlayerGuid).ExportToJson(JsonString);

// REST API / Database read:
FGameplayQuestSaveData RestoredData;
RestoredData.ImportFromJson(JsonString);
QuestManager->ImportSaveData(RestoredData);
```

---

## 9. Developer Console Commands & Slate Debugger HUD

During PIE or standalone testing, use the built-in developer console commands:

| Command | Description |
| :--- | :--- |
| `quest.list` | Dumps all active, completed, and failed quests for the local player to the console log. |
| `quest.progress <QuestTag> <ObjectiveTag> [Qty]` | Manually increments progress on an objective for rapid QA testing. |
| `quest.complete <QuestTag>` | Instantly completes an active quest and triggers rewards. |
| `quest.hud [0\|1]` | Toggles the lightweight on-screen Slate Debugger HUD. |

---

## 10. Troubleshooting & FAQ

**Q: My objective is not receiving events.**  
A: Ensure the event is broadcast with the exact matching GameplayTag, and verify if the objective has a `ZoneScopeTag` that matches the current world's `ZoneTag`.

**Q: How do I test late-joiner replication?**  
A: Start a dedicated server session with 2 players. Have Player 1 accept a quest and complete stage 1. Have Player 2 join late. Player 2's replicated `ActiveQuestList` and `OnRep_CompletedQuestTags` will automatically synchronize without any server multicast calls.

---

## Complete C++ & Blueprint API Reference (Extracted from Headers)

> Exact function signatures extracted directly from `Source/**/Public/*.h` (zero unverified names).

### `UGameplayObjectiveDefinition` (`Source\GameplayQuestFramework\Public\GameplayObjectiveDefinition.h`)

| Signature | Access |
| :--- | :---: |
| `virtual FGameplayTag GetEventChannelTag_Implementation() const` | BP Pure |
| `virtual bool MatchesEvent_Implementation(const FGameplayQuestEventPayload& Payload) const` | BP Native Event |
| `virtual int32 EvaluateProgressYield_Implementation(const FGameplayQuestEventPayload& Payload) const` | BP Native Event |

### `UGameplayQuestDataSubsystem` (`Source\GameplayQuestFramework\Public\GameplayQuestDataSubsystem.h`)

| Signature | Access |
| :--- | :---: |
| `/** Resolve a Quest Definition asset by its primary tag in O(1). */ UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Quest Framework\|Registry") UGameplayQuestDefinition* GetQuestDefinition(const FGameplayTag& QuestTag) const` | BP Callable |
| `/** Scan and register all quest definitions from asset registry. */ UFUNCTION(BlueprintCallable, Category = "Quest Framework\|Registry") void ScanAndRegisterAllQuests()` | BP Pure |
| `// ------------------------------------------------------------------------- // Cross-World Level Travel Cache Engine // ------------------------------------------------------------------------- /** * Stashes active quest states into the GameInstance travel cache before a level change. * Keyed by PlayerGuid (or controller unique net ID) to support coop and dedicated servers. */ UFUNCTION(BlueprintCallable, Category = "Quest Framework\|Travel") void CachePlayerQuestsForTravel(const FGuid& PlayerGuid, const TArray<uint8>& SerializedBuffer)` | BP Callable |
| `/** * Restores and removes active quest states from the travel cache upon landing in a new world. * Returns true if cached data was found and restored. */ UFUNCTION(BlueprintCallable, Category = "Quest Framework\|Travel") bool RestorePlayerQuestsFromTravel(const FGuid& PlayerGuid, TArray<uint8>& OutSerializedBuffer)` | BP Callable |
| `/** Checks whether there is active cached travel data for a player. */ UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Quest Framework\|Travel") bool HasTravelCacheForPlayer(const FGuid& PlayerGuid) const` | BP Callable |
| `/** Clears travel cache for a single player. */ UFUNCTION(BlueprintCallable, Category = "Quest Framework\|Travel") void InvalidateTravelCache(const FGuid& PlayerGuid)` | BP Pure |
| `/** Clears all travel caches across all players. */ UFUNCTION(BlueprintCallable, Category = "Quest Framework\|Travel") void InvalidateAllTravelCaches()` | BP Callable |
| `/** Returns total count of registered quest assets. */ int32 GetRegisteredQuestCount() const` | BP Callable |

### `UGameplayQuestDefinition` (`Source\GameplayQuestFramework\Public\GameplayQuestDefinition.h`)

| Signature | Access |
| :--- | :---: |
| `/** Retrieves the active objectives for a given stage index. */ UFUNCTION(BlueprintCallable, Category = "Quest Definition\|Query") void GetObjectivesForStage(int32 StageIndex, TArray<UGameplayObjectiveDefinition*>& OutObjectives) const` | BP Callable |
| `/** Native Asset Type for Asset Manager discovery. */ virtual FPrimaryAssetId GetPrimaryAssetId() const override` | BP Callable |

### `UGameplayQuestEventSubsystem` (`Source\GameplayQuestFramework\Public\GameplayQuestEventSubsystem.h`)

| Signature | Access |
| :--- | :---: |
| `/** Returns current world zone tag. */ UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Quest Framework\|World") FGameplayTag GetWorldZoneTag() const` | BP Callable |
| `/** Subscribe a Quest Manager to receive notifications for a specific event tag. */ UFUNCTION(BlueprintCallable, Category = "Quest Framework\|EventBus") void RegisterEventListener(const FGameplayTag& EventTag, UGameplayQuestManagerComponent* Listener)` | BP Pure |
| `/** Unsubscribe a Quest Manager from a specific event tag. */ UFUNCTION(BlueprintCallable, Category = "Quest Framework\|EventBus") void UnregisterEventListener(const FGameplayTag& EventTag, UGameplayQuestManagerComponent* Listener)` | BP Callable |
| `/** Remove a Quest Manager from all event channels (called on quest manager destroy/deactivation). */ UFUNCTION(BlueprintCallable, Category = "Quest Framework\|EventBus") void UnregisterAllForListener(UGameplayQuestManagerComponent* Listener)` | BP Callable |
| `/** Dispatches an event payload to all interested listeners matching the payload's EventTag. */ UFUNCTION(BlueprintCallable, Category = "Quest Framework\|EventBus") void BroadcastQuestEvent(UPARAM(ref) FGameplayQuestEventPayload& Payload)` | BP Callable |
| `/** Returns the number of registered listeners for an event tag. */ int32 GetListenerCountForTag(const FGameplayTag& EventTag) const` | BP Callable |

### `UGameplayQuestFunctionLibrary` (`Source\GameplayQuestFramework\Public\GameplayQuestFunctionLibrary.h`)

| Signature | Access |
| :--- | :---: |
| `/** Broadcast a Kill event across the quest system. */ UFUNCTION(BlueprintCallable, Category = "Quest Framework\|Events", meta = (WorldContext = "WorldContextObject")) static void BroadcastKillEvent( const UObject* WorldContextObject, AActor* Killer, AActor* Victim, FGameplayTag VictimTag )` | BP Pure |
| `static void BroadcastKillEvent( const UObject* WorldContextObject, AActor* Killer, AActor* Victim, FGameplayTag VictimTag )` | BP Callable |
| `static void BroadcastCollectEvent( const UObject* WorldContextObject, AActor* Collector, FGameplayTag ItemTag, int32 Quantity = 1 )` | BP Callable |
| `static void BroadcastInteractEvent( const UObject* WorldContextObject, AActor* Interactor, AActor* TargetActor, FGameplayTag InteractTag )` | BP Callable |
| `static void BroadcastAreaReachedEvent( const UObject* WorldContextObject, AActor* InstigatorPawn, FGameplayTag AreaTag )` | BP Callable |
| `static void BroadcastQuestEvent( const UObject* WorldContextObject, const FGameplayQuestEventPayload& Payload )` | BP Callable |
| `/** Returns true if the actor's quest status matches or descends from the specified status tag. */ UFUNCTION(BlueprintPure, Category = "Quest Framework\|Query") static bool HasQuestStatus(const AActor* TargetActor, FGameplayTag QuestTag, FGameplayTag StatusTag)` | BP Pure |
| `}` | BP Pure |

### `UGameplayQuestManagerComponent` (`Source\GameplayQuestFramework\Public\GameplayQuestManagerComponent.h`)

| Signature | Access |
| :--- | :---: |
| `/** Server-authoritative request to advance objective progress directly. */ UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Quest Framework\|Lifecycle") bool AdvanceObjectiveProgress(const FGameplayTag& QuestTag, const FGameplayTag& ObjectiveTag, int32 ProgressAmount)` | BP Callable |
| `/** Server-authoritative request to complete an active quest and grant rewards. */ UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Quest Framework\|Lifecycle") bool CompleteQuest(const FGameplayTag& QuestTag)` | BP Callable |
| `/** Server-authoritative request to fail an active quest. */ UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Quest Framework\|Lifecycle") bool FailQuest(const FGameplayTag& QuestTag, const FGameplayTag& FailureReasonTag)` | BP Callable |
| `/** Server-authoritative request to abandon an active quest. */ UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Quest Framework\|Lifecycle") bool AbandonQuest(const FGameplayTag& QuestTag)` | BP Callable |
| `// ------------------------------------------------------------------------- // Event Bus Processing // ------------------------------------------------------------------------- /** Dispatch a quest event to this manager for objective evaluation. */ virtual void ProcessQuestEvent(const FGameplayQuestEventPayload& Payload)` | BP Callable |
| `/** Checks whether the quest currently matches a specific status tag or parent status tag. */ UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Quest Framework\|Query") virtual bool HasQuestStatus(const FGameplayTag& QuestTag, const FGameplayTag& StatusTag) const` | BP Pure |
| `/** Returns true if the quest has completed. */ UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Quest Framework\|Query") bool IsQuestCompleted(const FGameplayTag& QuestTag) const` | BP Pure |
| `/** Returns true if the quest has failed. */ UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Quest Framework\|Query") bool IsQuestFailed(const FGameplayTag& QuestTag) const` | BP Pure |
| `/** Returns true if the quest is actively in progress. */ UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Quest Framework\|Query") bool IsQuestActive(const FGameplayTag& QuestTag) const` | BP Pure |
| `/** Retrieves the active quest record for a given quest tag. */ const FGameplayQuestRecord* GetActiveQuestRecord(const FGameplayTag& QuestTag) const` | BP Pure |
| `UFUNCTION() virtual void OnRep_FailedQuestTags(const FGameplayTagContainer& OldTags)` | C++ / UObject |
| `// ------------------------------------------------------------------------- // Delegates (Local Client & Server Observers) // ------------------------------------------------------------------------- UPROPERTY(BlueprintAssignable, Category = "Quest Framework\|Delegates") FOnQuestStatusChanged OnQuestStatusChanged` | C++ / UObject |
| `/** Hydrates active quest data from GameInstance data subsystem upon arriving in new world. */ UFUNCTION(BlueprintCallable, Category = "Quest Framework\|Travel") bool HydrateFromTravelCache(const FGuid& PlayerGuid)` | BP Callable |
| `// ------------------------------------------------------------------------- // Dual Persistence (Local Binary & Cloud Database JSON) // ------------------------------------------------------------------------- /** Exports all active, completed, and failed quests into a POD save data struct. */ UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Quest Framework\|Persistence") FGameplayQuestSaveData ExportSaveData(const FGuid& CharacterGuid) const` | BP Callable |
| `/** Hydrates the entire quest manager from a POD save data struct. */ UFUNCTION(BlueprintCallable, Category = "Quest Framework\|Persistence") bool ImportSaveData(const FGameplayQuestSaveData& InSaveData)` | BP Pure |
| `/** Registers an active in-memory quest definition (used by runtime systems or tests). */ UFUNCTION(BlueprintCallable, Category = "Quest Framework\|Query") void RegisterRuntimeQuestDefinition(UGameplayQuestDefinition* QuestDef)` | BP Callable |
| `protected: /** Replicated list of active quests using FFastArraySerializer. */ UPROPERTY(Replicated) FGameplayQuestRecordList ActiveQuestList` | BP Callable |

### `UGameplayQuestItemReward` (`Source\GameplayQuestFramework\Public\GameplayQuestReward.h`)

| Signature | Access |
| :--- | :---: |
| `virtual void GrantReward_Implementation(AActor* Recipient)` | BP Native Event |

### `AGameplayQuestTriggerVolume` (`Source\GameplayQuestFramework\Public\GameplayQuestTriggerVolume.h`)

| Signature | Access |
| :--- | :---: |
| `/** Manually trigger this volume with a specific overlapping actor. */ UFUNCTION(BlueprintCallable, Category = "Quest Trigger") bool TriggerForActor(AActor* OverlappingActor)` | BP Pure |
| `/** Resets trigger history so actors can trigger it again. */ UFUNCTION(BlueprintCallable, Category = "Quest Trigger") void ResetTriggerState()` | BP Callable |
| `protected: virtual void PostInitializeComponents() override` | BP Callable |
| `/** Set of actors that have already triggered this volume. */ UPROPERTY(Transient) TSet<TWeakObjectPtr<AActor>> TriggeredActors` | C++ / UObject |

### `UGameplayQuestGiverInterface` (`Source\GameplayQuestFramework\Public\Interfaces\IGameplayQuestGiverInterface.h`)

| Signature | Access |
| :--- | :---: |
| `/** Returns current visual marker/dialogue state tag (e.g. Quest.Giver.State.Available, InProgress, ReadyToTurnIn). */ UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Quest Framework\|Giver") FGameplayTag GetQuestGiverStateTag(const AActor* Interactor) const` | BP Native Event |
| `}` | BP Native Event |

### `UGameplayQuestInteractable` (`Source\GameplayQuestFramework\Public\Interfaces\IGameplayQuestInteractable.h`)

| Signature | Access |
| :--- | :---: |
| `/** Returns true if the Interactor is allowed to interact with this target. */ UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Quest Framework\|Interaction") bool CanInteract(const AActor* Interactor) const` | BP Native Event |
| `/** Called when interaction with this target occurs. */ UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Quest Framework\|Interaction") void OnQuestInteraction(AActor* Interactor)` | BP Native Event |
| `}` | BP Native Event |

### `UGameplayQuestManagerInterface` (`Source\GameplayQuestFramework\Public\Interfaces\IGameplayQuestManagerInterface.h`)

| Signature | Access |
| :--- | :---: |
| `}` | BP Native Event |

### `UGameplayQuestPartyProvider` (`Source\GameplayQuestFramework\Public\Interfaces\IGameplayQuestPartyProvider.h`)

| Signature | Access |
| :--- | :---: |
| `/** Fills OutMembers with all active actors currently in the same party as Requester. */ UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Quest Framework\|Party") void GetPartyMembers(const AActor* Requester, TArray<AActor*>& OutMembers) const` | BP Native Event |
| `/** Returns true if ActorA and ActorB belong to the same active party. */ UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Quest Framework\|Party") bool AreInSameParty(const AActor* ActorA, const AActor* ActorB) const` | BP Native Event |
| `/** Returns the current zone scope tag of a party member for cross-world co-op isolation. */ UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Quest Framework\|Party") FGameplayTag GetMemberZoneTag(const AActor* PartyMember) const` | BP Native Event |
| `}` | BP Native Event |

### `UCompositeObjectiveDefinition` (`Source\GameplayQuestFramework\Public\Objectives\CompositeObjectiveDefinition.h`)

| Signature | Access |
| :--- | :---: |
| `}` | BP Callable |
