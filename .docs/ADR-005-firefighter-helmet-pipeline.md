# ADR-005: Firefighter Helmet — Full Pipeline & Session Notes

**Date:** 2026-05-03  
**Status:** Implemented, visually confirmed in PIE  
**Scope:** `FAppearanceParams`, `AOpenCityCharacter`, `SK_CityCharacter` skeleton, `SM_Hat_FireHelmet` asset

---

## What Was Accomplished

### 1. Dead data removal — `HatStyle`

`FAppearanceParams` previously had an `FName HatStyle` field that was a stub with no wiring. It was removed:

- `Core/CharacterParams.h` — field deleted
- `Core/CharacterParams.cpp` — `AreValid()` no longer checks it
- `Tests/CoreMathTests.cpp` — replaced `FAppearanceParamsNamedHatValid` test with `FAppearanceParamsNullHatMeshValid` (null `HatMesh` is a valid state — roles without hats are normal)
- `Tests/SpawnTests.cpp` — removed `HatStyle` assignments from Officer and Firefighter test setup

### 2. Firefighter helmet FBX import

**Source file:** `Content/Props/Characters/Hats/FireHelmet.blend`  
**Exported asset:** `Content/Props/Characters/Hats/SM_Hat_FireHelmet.uasset`

**Scale pipeline problem and solution:**

Blender works in meters. UE's FBX importer auto-multiplies by 100 when the FBX header says "FBX_UNIT = centimeter → target = centimeter". The result was a helmet of ~0.244 UE units (invisible) or 24.4 m (giant), depending on import settings.

**Fix applied:**
1. In Blender Edit Mode, scaled mesh vertices ×100 (so the mesh is numerically in centimeter space even though Blender still treats them as meters — e.g. 24.4 cm becomes 24.4 m numerically in Blender).
2. Imported with `import_uniform_scale=0.01` via MCP to cancel UE's automatic ×100.
3. Result: bounds 24.4 × 38.5 × 25.5 cm — correct Lego-scale helmet.

**Pivot:** Set to bottom-center of the mesh, cleared to world origin in Blender before export.

### 3. Runtime asset loading — `StaticLoadObject` fix

`EnsureDefaultSwitchRoster` originally called `LoadObject<UStaticMesh>` to get the helmet at editor startup. `LoadObject` only returns assets already resident in the GC pool. The asset wasn't loaded yet, so it returned null — the Firefighter role had no hat.

**Fix:** Switched to `StaticLoadObject(UStaticMesh::StaticClass(), nullptr, path, nullptr, LOAD_None)` which performs a real synchronous disk load regardless of GC state.

### 4. GC pointer eviction between editor startup and PIE

Even after fixing the initial load, the `UStaticMesh*` stored in the `UCharacterDataAsset` at editor startup could be GC'd before PIE `BeginPlay` ran. Result: `HatMesh = nullptr` at apply time despite the log showing a successful load earlier.

**Fix:** `EnsureDefaultSwitchRoster` now calls `StaticLoadObject` unconditionally on every invocation (not just when `SwitchableCharacters.Num() == 0`). If the roster already exists, it patches the Firefighter entry's `HatMesh` pointer. Since `EnsureDefaultSwitchRoster` is called from `BeginPlay`, `ConfirmSwitchSelection`, `ToggleCharacterSwitchMode`, and `CycleSwitchSelection`, the pointer is always fresh by the time `ApplyCharacterData` runs.

```cpp
// Always reload — pointer may have been GC'd between editor startup and PIE
static const TCHAR* FireHelmetPath = TEXT("/Game/Props/Characters/Hats/SM_Hat_FireHelmet.SM_Hat_FireHelmet");
UStaticMesh* FireHelmet = Cast<UStaticMesh>(StaticLoadObject(
    UStaticMesh::StaticClass(), nullptr, FireHelmetPath, nullptr, LOAD_None));

if (SwitchableCharacters.Num() == 0)
{
    // ... build roster ...
}
else
{
    // Patch existing Firefighter entry in case pointer was GC'd
    for (UCharacterDataAsset* Data : SwitchableCharacters)
    {
        if (Data && Data->CharacterName.ToString() == TEXT("Firefighter"))
        {
            Data->Appearance.HatMesh = FireHelmet;
            break;
        }
    }
}
```

### 5. Hat attachment socket — `HatSocket` bone

The skeleton `SK_CityCharacter_Skeleton` already contained a bone named `HatSocket` at component-space Z=150 (12 cm above the `head` bone at Z=138). This bone was already correctly positioned at the skull top.

**Changes:**
- `FAppearanceParams::HatSocket` default changed from `"head"` → `"HatSocket"`
- `AttachToComponent` accepts bone names directly, so no UE socket asset was needed
- Test added: `Skeleton contains HatSocket bone for hat attachment` checks `FindBoneIndex("HatSocket") != INDEX_NONE`

### 6. Hat rotation correction — `HatSocket` bone roll

The `HatSocket` bone had a 90° roll baked into its bind pose (world rotation showed `roll=90°`). Any mesh attached to it would be tilted sideways.

**Fix** in `ApplyAppearanceData`, after `ApplyAttachmentMesh`:
```cpp
if (Appearance.HatMesh && HatMeshComponent)
    HatMeshComponent->SetRelativeRotation(FRotator(0.f, 0.f, -90.f));
```

This is applied once per role-switch and works for all future hat meshes.

---

## Base Character (`SK_CityCharacter`) Details

| Property | Value |
|---|---|
| Asset path | `/Game/Props/Characters/SK_CityCharacter` |
| Skeleton | `/Game/Props/Characters/SK_CityCharacter_Skeleton` |
| Source file | `Content/Props/Characters/` (FBX imported from Blender) |
| Capsule height | 1.8 m / 180 UE units |
| Material slots | `Skin`, `Face`, `Shirt`, `Pants`, `Shoes` (indices 0–4) |
| Shared materials | `M_Skin`, `M_Shirt`, `M_Pants`, `M_Accessory` |
| Shirt tint param | `ShirtTint` (vector parameter on `M_Shirt`) |
| Bones used for attachment | `head` (Z≈138), `HatSocket` (Z≈150), `hand_l`, `hand_r` |
| UE socket | None — attachment uses bone names directly |

**Shirt color policy** (`CharacterAppearancePolicy::ResolveShirtColor`):  
Role-based shirt colors are enforced in code, not data. The `Firefighter` role always gets red regardless of `ShirtColor` in `FAppearanceParams`. This is deliberate — it prevents accidental re-skinning.

---

## Architecture: Character Switching

```
[Player presses Tab]
    → ToggleCharacterSwitchMode()
        → EnsureDefaultSwitchRoster()   ← loads/patches FireHelmet here
        → opens UMG overlay

[Player presses Right/Left arrows]
    → CycleSwitchSelection(±1)
        → updates SelectedSwitchIndex
        → refreshes overlay display

[Player presses Enter]
    → ConfirmSwitchSelection()
        → EnsureDefaultSwitchRoster()   ← reloads FireHelmet again (safe)
        → CharacterData = SwitchableCharacters[SelectedSwitchIndex]
        → ApplyCharacterData()
            → ApplyAppearanceData()
                → ApplyAttachmentMesh(HatMeshComponent, HatMesh, "HatSocket")
                → SetRelativeRotation(0, 0, -90)  ← bone roll correction
```

**Input note:** Tab/arrows/Enter are polled via `PC->WasInputKeyJustPressed` in `Tick`, not through Enhanced Input bindings. This is acceptable for the switch UI but means it only works for locally-controlled players with a valid `PlayerController`.

---

## Test Coverage

| Test | File | What it checks |
|---|---|---|
| `FAppearanceParamsNullHatMeshValid` | `CoreMathTests.cpp` | Null `HatMesh` is valid (roles without hats) |
| `Skeleton contains head attachment anchor` | `CoreMathTests.cpp` | `head` bone exists in reference skeleton |
| `Skeleton contains HatSocket bone for hat attachment` | `CoreMathTests.cpp` | `HatSocket` bone exists — regression guard |
| `Skeleton contains left/right hand attachment anchor` | `CoreMathTests.cpp` | `hand_l`, `hand_r` bones exist |
| `FirefighterDataApplied` | `SpawnTests.cpp` | Firefighter has `CanFightFire` + `CanRescue` tags, GAS component present |

**Test run result as of this session:** 65/65 passed.

---

## What Remains

1. **Hat material** — `SM_Hat_FireHelmet` currently uses `/Engine/EngineMaterials/WorldGridMaterial` (grey checkerboard). A proper yellow/red material should be created at `Content/Props/Characters/Hats/M_Hat_FireHelmet`.

2. **Visual position fine-tuning** — The `HatSocket` bone position (Z=150) and the -90° roll correction bring the helmet to the right general area. Exact vertical seating may need a small translation offset after visual review in PIE with the camera close-up.

3. **Hat mesh material slot** — Once a material is assigned, add a test asserting `SM_Hat_FireHelmet` has at least one non-default material assigned (similar to the shirt material contract test).

4. **Other roles** — Officer and EMT have `nullptr` hat meshes. If a police cap or EMT hat is added later, the same pipeline applies: export from Blender at ×100 vertex scale, import with `import_uniform_scale=0.01`, attach to `HatSocket`.

5. **`ApplyCharacterData` called twice at BeginPlay** — `BeginPlay` calls `EnsureDefaultSwitchRoster`, then assigns `CharacterData = SwitchableCharacters[0]`, then calls `ApplyCharacterData()`. This is fine functionally but wastes one full material/attachment pass for non-locally-controlled characters. Low priority.

6. **Tier 3 test** — No `MovementTests.cpp` test covers role-switching while moving. The TESTPLAN.md manual test covers this but automation does not.

---

## Key Decisions

| Decision | Why |
|---|---|
| Bone name `"HatSocket"` instead of a UE socket | The bone already existed at the right height; UE sockets can't be created via Python scripting (SocketName is read-only post-construction). Bone names work identically with `AttachToComponent`. |
| `StaticLoadObject` instead of `LoadObject` | `LoadObject` only returns GC-resident assets. `StaticLoadObject` does a real disk load. Required because `EnsureDefaultSwitchRoster` runs at `BeginPlay` before assets are warm. |
| Reload on every `EnsureDefaultSwitchRoster` call | Prevents GC eviction between editor startup and PIE world initialization. Cost is one `StaticLoadObject` call per PIE character spawn — acceptable. |
| `-90° roll correction in code` | `HatSocket` bone has 90° roll in bind pose. Correcting in the skeleton would require re-exporting the character FBX. A one-line `SetRelativeRotation` is less risky and equally discoverable (commented). |
| `FAppearanceParams` as `USTRUCT`, no `UObject` | Keeps `Core/` clean. No GC overhead. The struct is owned by `UCharacterDataAsset` (a `UDataAsset`) which handles the UObject lifetime. |
