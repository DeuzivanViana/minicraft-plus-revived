# Interface Parts, Interface+, Chat and Commands: Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A Luau mod replaces the screens, menus and HUD of the game with parts that the game offers, and adds chat and commands.

**Architecture:** A script describes its screen once per tick through a `ui` object. `ModUi` places each part at once, answers with what the player did
to it, and records what has to be drawn. `ModScreen` is the display around it, `ModInterface` decides which mod shows what, and `Chat` owns messages
and permissions. The game only gets hooks: `Game::setDisplay`, the menus that can be arranged, the parts of the HUD, and one call per tick.

**Tech Stack:** C++20, Luau, SDL3

**Spec:** docs/superpowers/specs/2026-12-25-interface-mod-design.md, sections 3 to 5

## Global Constraints

- The game without mods looks and plays as before. `tests/reference` does not change.
- EXIT always closes a screen of a mod. The screens Mods, popups and transitions cannot be replaced.
- An error of a script opens the original screen and stops the scripts of that mod.
- `api` 3. Mods with 1 and 2 work without change. Up to 8 `keys` for each mod.
- Messages have up to 200 characters, a limit per player and time, no control characters, and are not saved.
- The game checks who may use a command, and checks every action on items again.
- Everything is in English for now. Data in JSON, actions in Luau.

## Review Focus

- An inventory that changes while its screen is open (an item is used up, a chest is broken): the selection stays inside, nothing is lost.
- Text with accents, or longer than its place: cut to the width, never drawn outside of the window.
- A guest that sends keys and taps while it types, or for a screen that is gone: ignored.
- Two guests with the same name: each command reaches exactly one of them.
- A mod that is turned off while a guest has its screen open: the screen closes, and the original opens the next time.

## Files

| File | Responsibility |
| --- | --- |
| `src/script/Environment` | Also passes tables, with limits |
| `src/minicraft/mod/ui/ModUi` | Parts: layout, focus, input, drawing list |
| `src/minicraft/mod/ui/ModScreen` | Display of one screen of a mod |
| `src/minicraft/mod/ui/ModInterface` | Which mod shows what; keys, HUD |
| `src/minicraft/mod/ui/MenuLayout` | Order and groups of the menus of the game (`menus.json`) |
| `src/minicraft/mod/chat/Chat` | Messages, commands (`commands.json`), permissions |
| `src/minicraft/mod/script/UiApi.cpp`, `PlayerApi.cpp` | What scripts see of all this |
| `mods/interface` | The mod `Interface+` |
| `tests/InterfaceTest.cpp`, `tests/ChatTest.cpp` | Tests |

---

### Task 1: Tables between scripts and the game

**Produces:** `Value::Kind::Table`, `Value::fields` (`std::vector<std::pair<std::string, Value>>`), `Value::tableOf(fields)`, `const Value* Value::find(name)`.
Tables of scripts arrive as `List` (1..n without other keys) or `Table`, up to 4 levels, 4096 values and 64 KB of text; anything else as `Other`.

- [ ] Tests in `ScriptTest`: a list, a table with fields, a nested one, both directions; a table inside itself, 5000 values and 1 MB of text arrive as `Other`
- [ ] Implement, run `ctest -R script`, commit

### Task 2: Parts and screens

**Produces:** `ModUi(state, area)` with `window tabs columns nextColumn endColumns space separator text icon bar button toggle list grid field key`,
`activated focus setText select`; `ModScreen(ModScripts*, script, function, Display* original, String argument)`;
`Display* ModInterface::replace(Display*)`, called by `Game::setDisplay`; `"interface"` in `mod.json`.

- [ ] Tests in `InterfaceTest`: a screen opens in place of the inventory; arrows move in a grid and between parts; ENTER and a second tap activate;
  a tap selects; typing into a field, also accents and backspace; letters do nothing else while typing; EXIT closes even if the script does not want it;
  an error opens the original; 3000 parts and an endless loop stop only the mod; `api` 2 with `interface` is refused; first mod wins
- [ ] Implement, commit

### Task 3: Actions on items, recipes, chests, quests

**Produces:** the methods of `player` and `ui` in the documentation: items, hold, drop, delete, take, recipes, craft, chest, store, takeOut, storeSame, quests, achievements.

- [ ] Tests: each action with keyboard; wrong numbers do nothing; crafting without the items is refused; the recipes are those of the station;
  chest actions after the chest is gone do nothing; `take` is refused outside of creative; what is stored plus what is held stays the same number
- [ ] Implement, commit

### Task 4: Keys, HUD, menus, mouse, swap without reopening the world

**Produces:** `"keys"` in `mod.json`, `key(name, player)`, `hud(ui, player)`, `ui:hide`, `ui:move`, `menus.json`, `platform::Window::Listener::mousePressed/mouseWheel`,
`ModReload` that only changes the scripts if every changed mod has no content of the world.

- [ ] Tests: a key opens a screen, can be changed and survives that the mod is off; menus are arranged, and an entry that is not named is at the end;
  the HUD hides and moves parts and is unchanged without a mod (`tests/reference`); turning an interface on in an open world keeps the same `Level`
- [ ] Implement, commit

### Task 5: Chat, commands and multiplayer

**Produces:** `Chat::submit(Player*, String)`, `Chat::tell`, `Chat::getMessages`; `commands.json` with `name usage help who cheat`; actions `TAB` and 16 bits
for keys of mods; `MessageType::Keys`; `protocol::VERSION` 2; `Host::setOperator`.

- [ ] Tests with two players: a message reaches both; control characters are removed and 200 is the limit; the sixth message in five seconds is refused;
  a guest cannot use commands of the host, can after `/allow`, and never `/kick`, `/allow`, `/deny`; cheats are refused in score mode; a guest opens the chat with
  its key and types; equal names get a number
- [ ] Implement, commit

### Task 6: `Interface+`

- [ ] Tests that load `mods/interface` from the repository: every screen opens without errors, at both widths, for host and guest; move, hold, drop, craft,
  store; each command once; one tick of the largest screen is short
- [ ] Write the mod, look at every screen in the real game, commit

### Task 7: Documentation

- [ ] `docs/modding.md` (API 3), `docs/architecture.md`, `AGENTS.md`, then all tests, commit, push
