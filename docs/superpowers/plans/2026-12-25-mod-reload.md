# Mod Reload and Developer Mode Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Turning a mod on or off counts at once, also with a world open, and the ImGui editor is part of the PC game as a mod that is off at first.

**Architecture:** Each registry can forget what mods added. `ContentMods::reloadAll` uses that and loads the mods again. `ModReload` puts saving, closing and reopening the world around it. `ModLoader` starts and stops the mods that were compiled into the game.

**Tech Stack:** C++20, SDL3, Dear ImGui, Boehm GC.

**Spec:** `docs/superpowers/specs/2026-12-25-interface-mod-design.md`, sections 1 and 2. Section 3 to 5 get a plan of their own.

## Global Constraints

- `tests/reference` does not change. Without mods the game stays as it is, except for Mods in the options of an open world.
- If the save fails, the reload is cancelled and the world stays open.
- A reload waits for `SaveWriter` and `ChunkGenerator`.
- `src` never mentions `mods/dev`. The editor is compiled by default on PC, not on Android, and is off until the player turns it on.

## Review Focus

- A mod that is broken after its files were changed: it is off with a message, the world opens, and its blocks come back when it is repaired.
- Turning a mod on and off again before leaving the screen: nothing is reloaded.
- Dozens of reloads: no list grows, and old scripts do not run or keep memory.
- Guests in the world: the player is asked first.
- Turning the editor off while the game is paused or a cheat is on: the game runs normally again.

### Task 1: Forgetting the content of mods

**Files:** modify `Tiles`, `Items`, `Recipes`, `EntityRegistry`, `ModCreature`, `Localization`, `SpriteLinker`, `SpriteAnimation`, `ModScripts`, `ContentMod`, `ContentMods`; test `tests/ModReloadTest.cpp`

**Produces:** `static void removeMods()` in each registry; `ModScripts::discardAll()`; `ContentMods::reloadAll()`; `ContentMods::hasChanges()`, which replaces `needsRestart()`.

- [ ] Tests: after `reloadAll` without the mod, its tile, item, recipe, creature, name and sprites are gone and the lists have their first sizes; with it they are back; the same after 30 reloads; a mod that was broken has an error and its repaired version loads; switching on and off again is no change.
- [ ] See them fail, implement, run, commit.

### Task 2: Reloading with a world open

**Files:** create `src/minicraft/mod/ModReload.{h,cpp}`; modify `SaveWriter`, `ModsDisplay`, `OptionsWorldDisplay`, localizations; test `tests/ModReloadTest.cpp`

**Produces:** `ModReload::canRun()`, `ModReload::Result run()` with `Applied`, `Reopening`, `SaveFailed`; `bool SaveWriter::waitUntilSaved()`.

- [ ] Tests: a block and a creature of a mod survive turning the mod off and on with the world open, and the player is at the same place; a save that fails leaves the world and the mods as they were; leaving the screen without a change does nothing; with a guest the player is asked.
- [ ] See them fail, implement, run, commit.

### Task 3: Developer mode

**Files:** modify `Mod.{h,cpp}`, `Window.{h,cpp}`, `ModsDisplay`, `CMakeLists.txt`, `mods/dev/**`, `platforms`, `.github/workflows/build.yml`; create `mods/dev/panels/ModsPanel.{h,cpp}`; test `tests/ModReloadTest.cpp`

**Produces:** `Mod::getId/getDescription/start/stop`; `ModLoader::getAll/isEnabled/setEnabled`; `WindowOverlay::detached()`. The choice is kept in `mods/built-in.json`.

- [ ] Tests, with a mod of the test: it does not start until it is turned on, ticks only while it is on, is stopped, and the choice is still there after a start.
- [ ] See them fail, implement, run. Start the real game in Xvfb: turn it on, F10, turn it off, F10; look at screenshots.
- [ ] Update `AGENTS.md`, `docs/modding.md`, `docs/architecture.md`, `mods/dev/README.md`, commit.
