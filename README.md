# Gameplay Quest Framework

> Zero-tick, authoritative **Unreal Engine 5.8+** C++ quest, objective, and state-machine framework using inverted GameplayTag event routing, `FFastArraySerializer` dirty-delta replication (zero multicast RPCs), and dual binary/JSON save persistence.

[![UE 5.8+](https://img.shields.io/badge/Unreal%20Engine-5.8%2B-black.svg?logo=unrealengine)](https://www.unrealengine.com)
[![Tests](https://img.shields.io/badge/Tests-33%20Automated-brightgreen.svg)](docs/USER_GUIDE.md)
[![License: MIT](https://img.shields.io/badge/License-MIT-gold.svg)](LICENSE)

![GameplayQuestFramework Banner](Resources/social-preview.png)

## Highlights
- **Zero-Tick Event Routing**: Inverted GameplayTag event dispatch via `UGameplayQuestEventSubsystem`.
- **Inline Data-Driven Quests**: Author quests and objectives directly in `UGameplayQuestDefinition` PrimaryDataAssets.
- **Cross-World Persistence**: `UGameplayQuestDataSubsystem` with dual binary/JSON serialization.
- **Pre-Compiled Win64**: Drop-in `.dll` + `.modules` included with 33 headless automation tests.

## How It Works

```mermaid
flowchart LR
    Event["Gameplay Event Tag"] --> Bus["UGameplayQuestEventSubsystem"]
    Bus --> Mgr["UGameplayQuestManagerComponent"]
    Def["UGameplayQuestDefinition (Inline Objectives)"] -.-> Mgr
    Mgr --> Rep["FFastArraySerializer Deltas (Zero Multicast RPCs)"]
    Mgr --> Save["UGameplayQuestDataSubsystem (Binary / JSON Save)"]
```

## Quick Install
1. Clone or extract into `Plugins/GameplayQuestFramework/`.
2. Enable **GameplayQuestFramework** under **Edit > Plugins > Gameplay**.

## Documentation
| Guide | Description |
| :--- | :--- |
| [docs/USER_GUIDE.md](docs/USER_GUIDE.md) | Full setup, objectives, event routing, persistence, and testing |
| [docs/API_REFERENCE.md](docs/API_REFERENCE.md) | Full C++ & Blueprint API reference (signatures, access & purpose) |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Event subsystem, objective definitions, and replication model |
| [CHANGELOG.md](CHANGELOG.md) | Version history |
| [CONTRIBUTING.md](CONTRIBUTING.md) | How to contribute, code style, and PR checklist |
| [SECURITY.md](SECURITY.md) | Private vulnerability reporting |

---
Part of the [**Unreal Essential Suite**](https://github.com/1SHAMAY1/Unreal-Essential-Suite) · [MIT License](LICENSE) · [Shankharaj Datta](https://www.linkedin.com/in/shankharaj-datta-45921a28a/)
