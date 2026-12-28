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
