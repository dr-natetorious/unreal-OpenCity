---
name: build-game
description: Build or clean-build only the OpenCity project module. Never rebuild shared Unreal Engine source tree. Never use destructive engine clean paths.
argument-hint: build or clean-build
user-invocable: true
---

# Build Game

Use this skill to compile OpenCity safely against the shared source-built engine.

## Golden rule
Never rebuild Unreal Engine repo.
Never run engine-level clean.
Only rebuild OpenCity target outputs.

## Standard project build
/apps/git/UnrealEngine/Engine/Build/BatchFiles/Linux/Build.sh OpenCityEditor Linux Development /apps/git/unreal-OpenCity/OpenCity.uproject -waitmutex

## Project clean-build (safe)
Step 1: remove OpenCity module outputs only
rm -f /apps/git/unreal-OpenCity/Binaries/Linux/libUnrealEditor-OpenCity*.so
rm -rf /apps/git/unreal-OpenCity/Intermediate/Build/Linux/UnrealEditor/OpenCity/

Step 2: run standard project build command

## Forbidden operations
- Any command that rebuilds or cleans /apps/git/UnrealEngine repo outputs
- Any use of -clean on OpenCityEditor without explicit user approval
- Any destructive command aimed at shared editor binaries

## Verification
After build, confirm:
- /apps/git/unreal-OpenCity/Binaries/Linux/libUnrealEditor-OpenCity.so exists
- /apps/git/UnrealEngine/Engine/Binaries/Linux/UnrealEditor still exists

If UnrealEditor is missing, stop and report incident immediately.
