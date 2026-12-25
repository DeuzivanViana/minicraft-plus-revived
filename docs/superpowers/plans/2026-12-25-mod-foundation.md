# Mod Foundation Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Worlds survive the removal of a mod, content can be registered without editing the loader, and the repository explains its rules.

**Architecture:** Names of mods contain a slash, so the loader can tell them from damaged vanilla names. Missing content is kept as placeholders (tiles, items) or as its saved line (entities). Entities are created by a registry.

**Tech Stack:** C++20, clang, CMake, CTest.

**Spec:** `docs/superpowers/specs/2026-12-25-mod-foundation-design.md`

## Global Constraints

- `tests/reference` is not changed. Saves of worlds without mods stay the same byte for byte.
- Names: letters without accents, digits, space and `-`, exactly one `/`, at most 100 characters.
- At most 4096 different missing tiles.
- Code, comments and guides in English. `LegacyLoad` is not changed.

## Review Focus

- Two missing tools with different durability in one inventory: they do not merge.
- The player wears the armor of a removed mod: the world still opens.
- A spawner of the creature of a removed mod: it does not become a zombie spawner.
- A damaged vanilla tile name: still grass.
- A save with thousands of invented tile names: refused with a message.

### Task 1: Names

**Files:** `src/minicraft/mod/ContentName.{h,cpp}`, `tests/ModContentTest.cpp`

**Produces:** `static bool ContentName::isFromMod(String name)`, true for a valid name of a mod in any case.

- [x] Test `mod_names_are_told_apart`, implement, run.

### Task 2: Missing content

**Files:** `level/tile/MissingTile`, `item/MissingItem`, `level/tile/Tiles`, `item/Items`, `level/Level.h`, `saveload/Load.cpp`, `saveload/Save.cpp`, `entity/ExplosionTileTicker.cpp`

**Produces:** `Tiles::contains(String)`, `Tiles::add(Tile*)`, `Items::add(Item*)`, `Level::missingEntities`.

- [x] Tests `missing_tiles_survive_loading`, `unknown_vanilla_tiles_become_grass`, `missing_items_survive_loading`, `missing_armor_moves_to_inventory`, `missing_entities_survive_loading`, `too_many_missing_tiles_are_refused`; see them fail; implement; run.

### Task 3: Registries

**Files:** `entity/EntityRegistry.{h,cpp}`, `saveload/Load.cpp`, `item/Items.cpp`

**Produces:** `EntityRegistry::add(String, Function<Integer, Entity*>*)`, `contains(String)`, `create(String, int)`.

- [x] Tests `registries_refuse_repeated_and_invalid_names`, `registered_entity_is_loaded`; implement; run all tests.

### Task 4: Repository

**Files:** `AGENTS.md`, `CLAUDE.md`, `docs/architecture.md`, `docs/modding.md`, `tests/CheckLayers.cmake`, `CMakeLists.txt`, `README.md`

- [x] CTest `layers_are_respected`; SHA-256 of the downloads; guides; all tests; package for Debian.
