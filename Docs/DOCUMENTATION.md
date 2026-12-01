# Shared Input Bindings

**Shared Input Bindings** is a key rebinding system built on Unreal's native Enhanced Input user settings. It gives every action separate keyboard/mouse and gamepad slots, block and allow lists, conflict rules, and a ready-sorted list for your controls menu. It also adds live sensitivity, axis inversion, dead zone and response curve values for your look and move input.

Version 1.0.0 — supports Unreal Engine 5.8.

---

## Table of Contents

1. [Quick Start](#quick-start)
2. [Core Concepts](#core-concepts)
3. [Action Key Settings Reference](#action-key-settings-reference)
4. [Remapping API](#remapping-api)
5. [Rules and Failure Reasons](#rules-and-failure-reasons)
6. [Sensitivity, Inversion and Dead Zones](#sensitivity-inversion-and-dead-zones)
7. [Project Settings Reference](#project-settings-reference)
8. [Saving Bindings](#saving-bindings)
9. [Troubleshooting](#troubleshooting)
10. [Version History](#version-history)

---

## Quick Start

### 1. Turn on Enhanced Input user settings

In `Project Settings → Engine → Enhanced Input → User Settings`:

- enable **Enable User Settings**,
- set **User Settings Class** to `SharedInputBindingsUserSettings`.

### 2. Make actions remappable

On each Input Action the player may rebind, set **Player Mappable Key Settings** to `Shared Player Mappable Key Settings` and fill in:

- **Name**: the mapping name, unique across the game, e.g. `Jump`. Every remapping function takes it.
- **Display Name**: the label shown in your controls menu.
- **Category Id** and **Sort Order**: where the action appears in the menu.

In your Input Mapping Contexts, leave each mapping's **Setting Behavior** on *Inherit Settings From Action*. An action without key settings is not remappable at all.

### 3. Register your mapping contexts with the user settings

Add mapping contexts with **Notify User Settings** enabled, so their keys are registered as player-mappable:

```cpp
FModifyContextOptions Options;
Options.bNotifyUserSettings = true;
InputSubsystem->AddMappingContext(MappingContext, Priority, Options);
```

### 4. Build the controls menu

```cpp
USharedInputBindingsUserSettings* Bindings = USharedInputBindingsLibrary::GetSharedInputBindingsUserSettings(PlayerController);

// One entry per category, actions already sorted.
for (const FSharedInputBindingCategoryView& Category : Bindings->GetBindingsForDisplay())
{
    for (const FName MappingName : Category.MappingNames)
    {
        const FText Label = Bindings->GetMappingDisplayName(MappingName);
        const FKey Key = Bindings->GetMappedKey(MappingName, ESharedInputBindingDevice::KeyboardMouse, 0);
        // ... create a row
    }
}

// When the player presses a new key for a slot:
FGameplayTagContainer FailureReasons;
if (Bindings->MapKey(MappingName, ESharedInputBindingDevice::KeyboardMouse, SlotIndex, NewKey, FailureReasons))
{
    Bindings->ApplySettings();
    Bindings->AsyncSaveSettings();
}
```

Every function is also available in Blueprint. To capture the key, a "press a key" widget such as the *Shared Input Box* from the **Shared Menu Widgets** plugin works well. Use `GetDeviceForKey` to pick the device slot for the key it captured.

---

## Core Concepts

| Piece | Class | Role |
|---|---|---|
| **User Settings** | `USharedInputBindingsUserSettings` | Subclass of the engine's `UEnhancedInputUserSettings`. Enforces the rules, owns the remapping functions and the live input values. One per local player. |
| **Key Settings** | `USharedPlayerMappableKeySettings` | Per-action rules and menu placement, set on the Input Action (or overridden on one mapping). |
| **Project Settings** | `USharedInputBindingsDeveloperSettings` | Slot counts, global block list, default conflict rules and the menu categories. |
| **Library** | `USharedInputBindingsLibrary` | Blueprint helpers to get the user settings and a key's device. |
| **Input Modifiers** | `Shared Scalar`, `Shared Inversion`, `Shared Dead Zone`, `Shared Response Curve` | Read live sensitivity, inversion, dead zone and response curve values from the user settings. |

**Two devices, separate slots.** Every action has keyboard/mouse slots and gamepad slots, numbered from 0 for each device. Mouse buttons count as keyboard and mouse. A gamepad key can never go into a keyboard slot, or the reverse. By default an action has 2 keyboard/mouse slots and 1 gamepad slot.

**Native Enhanced Input underneath.** Bindings live in the engine's key profiles and are saved by the engine. Key profiles, `ApplySettings`, `SaveSettings` and the engine's own Blueprint nodes all keep working. The plugin adds the rules on top: the engine's `MapPlayerKey`, `UnMapPlayerKey` and `ResetAllPlayerKeysInRow` follow them too.

**Rejected means unchanged.** A remapping that breaks a rule changes nothing and returns the reasons as gameplay tags, so your UI can explain the refusal.

**One action, several bindings.** To let the player rebind each direction of a movement action separately, set the mapping's **Setting Behavior** to *Override Settings* in the mapping context. Give each mapping its own key settings and Name (e.g. `MoveForward`, `MoveLeft`).

---

## Action Key Settings Reference

`Shared Player Mappable Key Settings`, set on an Input Action or on one mapping that overrides its action's settings. It extends the engine's `Player Mappable Key Settings`, so **Name** and **Display Name** come from there.

| Field | Default | Description |
|---|---|---|
| `Category Id` | — | Controls menu category, picked from the categories defined in Project Settings. Also the conflict group when `Default Conflict Scope` is Category. **Display Category** follows it and is read-only. |
| `Sort Order` | 0 | Position inside the category, lower first. Ties sort by display name. |
| `Allow Keyboard Mouse Remapping` | `true` | Off: the player cannot change this action's keyboard/mouse slots. |
| `Allow Gamepad Remapping` | `true` | Off: the player cannot change this action's gamepad slots. |
| `Allowed Keys` | empty | If not empty, only these keys can be bound. |
| `Blocked Keys` | empty | Keys this action can never take, added to the global block list. |
| `Conflict Group` | None | Actions only conflict with others in the same group. None uses the project's `Default Conflict Scope`. |
| `Conflict Policy` | Block (off) | Replaces the project's `Default Conflict Policy` for this action when enabled. |

A slot whose device has remapping turned off is **protected**: no rule (Replace, a move or a reset of another action) can take its key away.

---

## Remapping API

Get the user settings with `GetSharedInputBindingsUserSettings(PlayerController)`. It returns null when Enhanced Input uses another User Settings Class.

Every function takes an optional `ProfileId`: empty means the active key profile. Editing a profile other than the active one only affects live input once that profile is activated.

### Remapping

| Function | Description |
|---|---|
| `MapKey(Name, Device, SlotIndex, Key, OutFailureReasons)` | Binds a key to a slot, creating the slot if the mapping context did not author it. Under Replace or Move To Target Slot, the slots giving up the key are cleared too. Returns false with the reasons when rejected. |
| `CanMapKey(Name, Device, SlotIndex, Key, OutFailureReasons, OutConflictingMappings, OutMovedFromSlotIndex)` | Checks a binding without applying it. `OutConflictingMappings` lists the actions that would lose the key under Replace, and `OutMovedFromSlotIndex` the slot it would leave under Move To Target Slot (-1 otherwise). Use it for a "Replace?" prompt. |
| `ClearKey(Name, Device, SlotIndex, OutFailureReasons)` | Leaves the slot unbound. |
| `ResetKeys(Name, Device, OutFailureReasons)` | Restores the default keys of every slot of the action on one device. Slots that cannot be reset report their reasons; the others still reset. |

After a successful change, call `ApplySettings`, then `SaveSettings` or `AsyncSaveSettings` (both from the engine).

### Reading

| Function | Description |
|---|---|
| `GetMappedKey(Name, Device, SlotIndex)` | The key in a slot, or an invalid key when it is empty. |
| `GetBindingsForDisplay()` | Remappable actions grouped by category, both sorted for the menu. Categories follow their `Sort Order`; uncategorized actions come last, under a category with Id None. |
| `GetMappingDisplayName(Name)` | The action's display name, for rows and conflict prompts. Falls back to the mapping name. |
| `GetKeySettings(Name)` | The action's Shared key settings (read-only in Blueprint), or null for another settings class. |
| `GetDeviceForKey(Key)` | The device family of a key (library and user settings). |
| `GetKeyProfileIds(UserSettings)` | Ids of every key profile (library). Create and switch profiles with the engine's Enhanced Input nodes. |

### Events

| Event | Fires when |
|---|---|
| `OnBindingsChanged` | Once after a map, clear or reset that changed any slot, when every affected action is updated. Refresh all your rows here: a Replace or a move can change other rows too. |

The engine's `OnSettingsChanged` still fires too, once per changed slot.

---

## Rules and Failure Reasons

A rejected remapping returns one or more of these tags in `OutFailureReasons`. All are under `SharedInputBindings.Failure`:

| Tag | Reason |
|---|---|
| `UnknownProfile` | No key profile has this id. |
| `UnknownMapping` | No registered mapping has this name. See [Troubleshooting](#troubleshooting). |
| `InvalidSlot` | The slot is beyond the device's slot limit, or does not exist and cannot be created. |
| `UnknownDevice` | The call targets no device, or one other than keyboard/mouse or gamepad. |
| `WrongDevice` | The key belongs to the other device family than the slot. |
| `RemappingDisabled` | The action cannot be remapped on this device. |
| `KeyBlocked` | The key is on the global or the action's block list. |
| `KeyNotAllowed` | The action has an allow list that does not contain the key. |
| `DuplicateInAction` | Another slot of the same action already holds the key, and `Same Action Key Policy` is Reject. |
| `Conflict` | Another action in the same conflict group holds the key, and the conflict policy is Block. |
| `ProtectedConflict` | The key is held by a protected slot that would have to give it up. |

### Conflicts between actions

When the new key is already bound to another action **in the same conflict group**, the action's conflict policy decides:

| Policy | Result |
|---|---|
| **Allow** | Both actions keep the key. |
| **Block** (default) | The binding is rejected with `Conflict`. |
| **Replace** | The key is cleared from the other actions, then bound. |

Conflict groups: an action's explicit `Conflict Group` wins. Without one, `Default Conflict Scope` decides. **Global** (default) puts every action without a group into one shared group; **Category** uses the action's `Category Id`. Explicit groups never conflict with that fallback group.

### Same key in two slots of one action

`Same Action Key Policy`: **Reject** (default) refuses it with `DuplicateInAction`. **Move To Target Slot** moves the key out of the other slot into the new one.

### Resets

`ResetKeys` restores the defaults authored in the mapping context. A default key held by another action is taken back from it, unless that action's conflict policy is Allow. The reset is refused when a protected slot holds the key.

---

## Sensitivity, Inversion and Dead Zones

The user settings hold live values that four input modifiers read every frame, so these options work without rebuilding mapping contexts.

| Modifier | Reads | Effect |
|---|---|---|
| `Shared Scalar` | `GetInputScalar(Key)` per axis (`X Axis Key`, `Y Axis Key`, `Z Axis Key`) | Multiplies each axis. Unset axes stay at 1. Clamped between `Min Value Clamp` and `Max Value Clamp` (0–10). |
| `Shared Inversion` | `GetInputFlag(Key)` for `Invert X Key` and `Invert Y Key` | Negates each axis whose flag is set. |
| `Shared Dead Zone` | `GetInputScalar` for `Inner Dead Zone Key` and `Outer Dead Zone Key` | Ignores input below the inner threshold and remaps the rest to 0–1 up to the outer threshold, like the engine's Dead Zone. Unset keys use `Default Inner Dead Zone` (0.2) and `Default Outer Dead Zone` (1). `Type` is Axial, Smoothed Radial or Unscaled Radial. |
| `Shared Response Curve` | `GetInputScalar` for `Exponent Key` | Raises the stick's magnitude to the exponent, keeping its direction: 1 is linear, higher gives finer aim near the center. Clamped to 0.1–10; unset uses `Default Exponent` (1). |

Setup, e.g. for mouse sensitivity and invert Y:

1. On the `Mouse2D` mapping of your look action, add a **Shared Scalar** modifier with both axis keys set to `MouseSensitivity`, and a **Shared Inversion** modifier with `Invert Y Key` set to `InvertMouseY`.
2. From your settings code, call `SetInputScalar("MouseSensitivity", 1.5)` and `SetInputFlag("InvertMouseY", true)`.

Use different keys per device (e.g. `InvertGamepadLookY` on the gamepad look mapping) to make them separate options.

For gamepad sticks, put the modifiers on the thumbstick mapping (not the action, so the mouse is unaffected) in this order: **Shared Dead Zone**, **Shared Response Curve**, **Shared Scalar**, **Shared Inversion**. The Shared Dead Zone replaces any engine Dead Zone on that mapping; keeping both applies two dead zones. Use separate keys for look and move, e.g. `GamepadLookInnerDeadZone` and `GamepadMoveInnerDeadZone`.

Keep `Type` on **Smoothed Radial** (the default) for shooters and most 3D games: aim and movement keep their exact direction, diagonals feel even, and input ramps up from 0 past the inner threshold. Axial snaps input toward straight lines (grid or 2D movement), and Unscaled Radial jumps to the inner value instead of ramping up.

> These values are **not saved**. Whatever owns the option (your settings system or save game) must set them again at startup, once the player controller exists.

---

## Project Settings Reference

`Project Settings → Plugins → Shared Input Bindings` (class `USharedInputBindingsDeveloperSettings`, saved to `DefaultGame.ini`). These rules apply once `SharedInputBindingsUserSettings` is the Enhanced Input User Settings Class.

### Slots

| Setting | Default | Description |
|---|---|---|
| `Max Keyboard Mouse Slots` | 2 (1–7) | Binding slots per action for keyboard and mouse. |
| `Max Gamepad Slots` | 1 (1–7) | Binding slots per action for gamepad. |

### Rules

| Setting | Default | Description |
|---|---|---|
| `Global Blocked Keys` | Mouse and stick axes | Keys no action can be bound to. The defaults (`MouseX`, `MouseY`, `Mouse2D` and the gamepad stick axes) drive look and movement and make no sense on a button action. |
| `Default Conflict Scope` | Global | Conflict group of actions without an explicit `Conflict Group`. See [Conflicts between actions](#conflicts-between-actions). |
| `Default Conflict Policy` | Block | Used by actions that do not override their conflict policy. |
| `Same Action Key Policy` | Reject | Binding a key held by another slot of the same action: reject it, or move it to the target slot. Resets have their own handling. |

### Display

| Setting | Default | Description |
|---|---|---|
| `Categories` | empty | Controls menu categories: `Id` (referenced by actions), `Display Name`, `Sort Order` (lower first). |

---

## Saving Bindings

Bindings are stored by the engine's Enhanced Input user settings, in a save game slot (`<Project>/Saved/SaveGames` in the editor). The engine loads them when the local player is created.

- Call `SaveSettings` or `AsyncSaveSettings` after remapping, for example when the player leaves the controls menu. Nothing is saved automatically.
- Saved bindings are matched to actions by mapping **Name**. Renaming an action's mapping name loses the player's binding for it, which returns to its default.

---

## Troubleshooting

Remapping failures are reported through the failure tags, not the log. Print `OutFailureReasons` first. The few warnings the plugin logs go to **`LogSharedInputBindings`**.

**`GetSharedInputBindingsUserSettings` returns null.**
Enable User Settings is off, or User Settings Class is not `SharedInputBindingsUserSettings` (see [Quick Start](#1-turn-on-enhanced-input-user-settings)).

**An action is missing from the menu, or every call returns `UnknownMapping`.**
The action has no Player Mappable Key Settings, its **Name** is empty, or its mapping context was added without **Notify User Settings**. An action with no key settings cannot be remapped at all.

**A key is refused with `KeyBlocked`.**
It is on `Global Blocked Keys`, whose defaults block the mouse and stick axes, or on the action's own `Blocked Keys`.

**A gamepad key cannot be bound (`WrongDevice` or `RemappingDisabled`).**
The slot belongs to the other device family, or the action has gamepad remapping turned off. Use `GetDeviceForKey` on the captured key to pick the device, and check `Allow Gamepad Remapping`.

**Editing one action changes another.**
Both use the same mapping **Name**. Names must be unique across the game.

**Bindings are lost after a restart.**
`SaveSettings` or `AsyncSaveSettings` was never called, or an action's mapping Name changed since the bindings were saved.

**Sensitivity or inversion resets after a restart.**
Input values are live only. Restore them from your own settings at startup, after the player controller exists.

---

## Version History

### 1.0.0

- Initial release: separate keyboard/mouse and gamepad slots, global and per-action block and allow lists, conflict groups and policies, same-action duplicate policy, protected slots.
- Remapping API with validation (`CanMapKey`), failure reasons as gameplay tags, and a menu-ready sorted view.
- Menu categories defined in project settings.
- Shared Scalar, Shared Inversion, Shared Dead Zone and Shared Response Curve input modifiers with live input values.
