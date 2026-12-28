# Gameplay Quest Framework — Architecture

**Target Engine:** Unreal Engine 5.8+  
**Tests:** 33 `IMPLEMENT_SIMPLE_AUTOMATION_TEST` headless tests

## Core Components
- **`UGameplayQuestEventSubsystem`**: Inverted GameplayTag event routing eliminating per-frame polling.
- **`UGameplayQuestDefinition` & `UGameplayObjectiveDefinition`**: PrimaryDataAsset quest/objective definitions (Collect, Composite, Interact, Kill, ReachArea, Timer).
- **`UGameplayQuestManagerComponent` / `UGameplayQuestGiverComponent`**: Authoritative quest lifecycle management using `FFastArraySerializer` replication (zero multicast RPCs).
- **`UGameplayQuestDataSubsystem`**: Cross-world travel persistence with dual binary and JSON serialization.
