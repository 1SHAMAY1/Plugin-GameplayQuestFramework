# Gameplay Quest Framework `v1.0.0` (Unreal Engine 5.8+)

Zero-tick, authoritative **Unreal Engine 5.8+** C++ quest, objective, and state-machine framework using inverted GameplayTag event routing, `FFastArraySerializer` dirty-delta replication (zero multicast RPCs), and dual binary/JSON save persistence.

## Key Features
- **Zero-Tick Event Routing:** Inverted GameplayTag event dispatch via `UGameplayQuestEventSubsystem`.
- **Inline Data-Driven Quests:** Author quests and objectives directly in `UGameplayQuestDefinition` PrimaryDataAssets.
- **Zero Multicast RPCs:** Dirty-delta `FFastArraySerializer` replication and `RepNotify` updates.
- **Dual Persistence:** `UGameplayQuestDataSubsystem` with binary and JSON serialization across level transitions.

## Verification (UE 5.8.4 Headless)
- **Automation Tests:** `33/33` passing (`0` failures; `10` tests log benign headless `LogSpawn: World has no context` teardown warnings).

## Installation
1. Download `GameplayQuestFramework-UE5.8-v1.0.0.zip` and extract into your project's `Plugins/` folder.
2. Enable **GameplayQuestFramework** under **Edit → Plugins → Gameplay** and restart the editor.

## Included
- Clean `Source/` for `GameplayQuestFramework`
- Pre-compiled Win64 Editor binaries (`Binaries/Win64/*.dll` + `UnrealEditor.modules`, zero `.pdb`)
- Black-and-white vector icon (`Resources/Icon128.png`)

**License:** [MIT](LICENSE) · Part of the [Unreal Essential Suite](https://github.com/1SHAMAY1/Unreal-Essential-Suite)
