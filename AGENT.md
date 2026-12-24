# AGENT.md

OpenCity operating guide for agent-driven edits.

## 1) Quick Start (read this first)

- Engine is source-built and shared: `/apps/git/UnrealEngine`
- Project is: `/apps/git/unreal-OpenCity`
- Build target is `OpenCityEditor` against existing engine binaries
- Never rebuild or clean the shared engine repo unless explicitly requested

Primary commands:

```bash
# Build project target
/apps/git/UnrealEngine/Engine/Build/BatchFiles/Linux/Build.sh \
  OpenCityEditor Linux Development \
  /apps/git/unreal-OpenCity/OpenCity.uproject -waitmutex

# Run tests
bash Tools/run_tests.sh

# Open editor (interactive)
/apps/git/UnrealEngine/Engine/Binaries/Linux/UnrealEditor \
  /apps/git/unreal-OpenCity/OpenCity.uproject &
```

## 2) Hard Guardrails

- Never use `-clean` on `OpenCityEditor` unless the user explicitly requests and confirms risk.
- Never run destructive operations in `/apps/git/UnrealEngine` as part of normal project work.
- Build and clean-build actions must be project-scoped to OpenCity outputs.
- Treat test skips as failures-to-run, not as passing state.

Project-only clean-build:

```bash
rm -f /apps/git/unreal-OpenCity/Binaries/Linux/libUnrealEditor-OpenCity*.so
rm -rf /apps/git/unreal-OpenCity/Intermediate/Build/Linux/UnrealEditor/OpenCity/
```

## 3) Progressive Discovery Workflow

When handling a task, discover in this order:

1. Intent and scope: what system is changing (`Core`, actor layer, assets, tests).
2. Safety and constraints: can this be done without touching shared engine outputs.
3. Source of truth: relevant C++ classes, tests, and content assets.
4. Build and validate: compile target, then run tests and verify execution actually happened.
5. Editor-only steps: only if runtime/content wiring requires it.

## 4) Architecture Rules

### Core layer (`Source/OpenCity/Core/`)

- No `UObject`, `AActor`, `UActorComponent` base classes.
- `USTRUCT` is allowed.
- Keep logic deterministic and testable.
- No `GEngine`, `GWorld`, or `UGameplayStatics`.

### Actor layer (`Character/`, `Vehicle/`, `City/`, `GameMode/`)

- Thin wrappers over Core logic.
- Do not duplicate logic that can live in Core.
- Use `TObjectPtr<T>` for UPROPERTY UObject members.
- Default `bCanEverTick = false` unless tick is required.
- Use Enhanced Input and `NotifyControllerChanged()` for input context setup.

## 5) Testing Policy

No feature is complete without corresponding tests.

Tiers:

- Tier 1: `Tests/CoreMathTests.cpp`
- Tier 2: `Tests/SpawnTests.cpp`
- Tier 3: `Tests/MovementTests.cpp`
- Tier 4: `Tests/TESTPLAN.md` (manual)

Failure protocol: fix Tier N before Tier N+1.

Execution guard:

- `bash Tools/run_tests.sh` can skip if build output is missing.
- Confirm runner banner includes: `[run_tests] Running all OpenCity tests...`

## 6) Character Pipeline Standards

### Skeleton and binding

- One shared humanoid skeleton for standard Lego characters.
- Required bones (17): root, pelvis, spine, head, upperarm_l, forearm_l, hand_l, upperarm_r, forearm_r, hand_r, prop_r, thigh_l, calf_l, foot_l, thigh_r, calf_r, foot_r.
- Final binding uses armature modifiers plus rigid vertex groups (no final mesh-to-bone parenting).

### Animation set

- Shared core action set across compatible characters.
- Current locomotion: firefighter `AN_FF_Walk_Basic`, police `AN_PO_Walk_Basic`.
- Target: migrate to shared `AN_Base_Walk_Basic`.
- Role-specific additive actions remain allowed.

### Data-driven gameplay

- Differentiate characters by visuals, tags, and ability sets.
- Avoid per-character custom rigs/classes when data assets can express variation.

## 7) Scale and Constants

- 1 meter = 100 UE units.
- Keep gameplay constants in named params structs or `constexpr` values.
- Do not inline magic numbers in core logic.

## 8) Logging and Output Hygiene

- Keep agent-generated diagnostics inside the repo.
- Default location: `Saved/Logs/agent/`.
- Avoid writing ad hoc logs outside repository paths when an in-repo path exists.

## 9) Out of Scope

- Do not introduce new skeleton families without explicit approval.
- Do not create non-scalable one-off pipelines for character variants.
