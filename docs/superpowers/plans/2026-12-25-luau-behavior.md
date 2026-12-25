# Luau Behavior Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Mods add creatures, bosses, projectiles and items with effects, whose data is JSON and whose actions are Luau scripts.

**Architecture:** `src/script` wraps Luau behind plain C++ values and knows nothing of the game. `src/minicraft/mod/script` offers the versioned API on top of it. `ContentMod` reads the new files; `ModCreature`, `ModProjectile`, `ScriptedItem` and `ScriptedTool` are what exists in the world.

**Tech Stack:** C++20, Luau 0.751 (compiler and VM only), Boehm GC.

**Spec:** `docs/superpowers/specs/2026-12-25-luau-behavior-design.md`

## Global Constraints

- `tests/reference` does not change. Without mods no random number is drawn and no entity is added that was not before.
- Limits of a mod: 32 MB of memory, 250 ms in each tick, 1 s to load, 500 creatures, 500 projectiles, 200 scripts of up to 256 KB, 200 living creatures made by scripts, 500 living projectiles, 32 values and 1 KB in `data`.
- Only `src/script` includes Luau. Only source code is loaded. Scripts get numbers (`eid`), never pointers.
- `"api": 2` is needed for `script`, `creatures.json` and `projectiles.json`. Mods with `"api": 1` load as before.

## Review Focus

- A script that keeps a creature after its death: `isValid()` is false, using it is an error with file and line, the game goes on.
- A slow phone that is paused by the system in the middle of a script: only the processor time of the thread counts, so the mod is not turned off.
- `string.find` and `string.split` with huge texts, which have no points where Luau can interrupt them: refused before they start.
- Leaving a world in the middle of the fight and opening another one: no boss bar and no creature of the old world.
- A save whose `data` or health was damaged or edited: the creature loads with empty `data` and at most its full health.

### Task 1: Sandbox

**Files:** create `src/script/Environment.{h,cpp}`; modify `CMakeLists.txt`, `tests/CheckLayers.cmake`; test `tests/ScriptTest.cpp`

**Produces:** in namespace `script`: `Value` (nil, boolean, number, text, or object with a type and an `int64_t` id), `Error` (a message), `Limits`, and `Environment` with `addFunction(library, name, Function)`, `addType(ObjectType)`, `run(file)`, `call(file, function, arguments)`, `startTick()`.

- [x] Tests: values go in and out; `require` shares code, and refuses cycles and unknown names; errors name file and line; endless loop, `pcall` around an endless loop, endless memory, huge `string.find`, bytecode, deep recursion and changes to `string` are refused; there is no `io`, `os`, `loadstring` or `debug`; a second script does not see the globals of the first.
- [x] See them fail, implement, run, commit.

### Task 2: Creatures and projectiles

**Files:** create `src/minicraft/mod/ModCreature.{h,cpp}`, `ModProjectile.{h,cpp}`, `ModSpawner.{h,cpp}`, `script/ModScripts.{h,cpp}`; modify `ContentMod`, `ContentMods`, `Entity.h`, `Mob`, `ClassRegistry.cpp`, `Save.cpp`, `Load.cpp`, `Level.cpp`, `Renderer.cpp`, `Updater.cpp`; test `tests/ScriptedModTest.cpp`

**Consumes:** `script::Environment`. **Produces:** `ModScripts::callback(file, function, arguments)`, `ModScripts::toValue(Entity*)`, `ModCreature::Kind`, `ModProjectile::Kind`.

- [x] Tests: wrong files turn off the whole mod with a message; a creature follows, shoots, uses `data`, is saved and loaded with and without its mod; damaged `data`; an error in `tick` stops only that mod and tells the player; the limits of living creatures; one boss for each level; natural spawning happens with a rule; drops and score; the bar of the boss.
- [x] See them fail, implement, run, commit.

### Task 3: Items with scripts

**Files:** create `src/minicraft/mod/ScriptedItem.{h,cpp}`; modify `item/Item.h`, `item/ToolItem.h`, `Player.cpp`, `ContentMod.cpp`; test `tests/ScriptedModTest.cpp`

**Produces:** `Item::onSwing(Player*)`, `Item::onHit(Player*, Mob*, int damage)`, both empty for the items of the game.

- [x] Tests: `use` spends one item only when it returns true; copies and saved items keep the script; `hit` gets the player, the target and the damage; a guest is the player that a script gets.
- [x] See them fail, implement, run, commit.

### Task 4: The Ruby King

**Files:** `mods/example/**`; test `tests/ScriptedModTest.cpp`

- [x] Test: the crown summons the king at night, the king changes to its second phase below half of its health, dies and drops rubies.
- [x] See it fail, write the scripts and the pictures, run, look at a screenshot, commit.

### Task 5: Guides and checks

**Files:** `docs/modding.md`, `docs/architecture.md`, `AGENTS.md`, `ChangeLog.md`, `Credits.md`

- [x] Write the reference of the API, update the table of stages and layers.
- [x] Build with `-DMINICRAFT_DEV_MOD=ON` and for Android (arm64), run all tests, review the whole diff, push to `main`.
