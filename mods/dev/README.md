# Developer mod

An editor for the running game, in the style of a game engine, made with [Dear ImGui](https://github.com/ocornut/imgui).
Turn on **Developer Mode** in Options, Mods. Then **F10** opens and closes it. The game keeps running in the middle, and the panels around it can be moved, stacked and hidden.

| Panel | What it does |
| --- | --- |
| Entities | Lists everything that lives on the level, by type |
| Inspector | Shows and changes the selected entity or block |
| Map | Shows the generated part of the level; a click teleports the player |
| Items | Gives any item, drops it on the ground or puts it in the hand |
| Player | God mode, noclip, endless stamina and food, speed, stats, potion effects, teleport |
| World | Time, game speed, game mode, difficulty, level, recipes, saving |
| Creatures | Chooses what the *Create* tool creates, those of mods too, creates spawners, removes creatures |
| Blocks | Chooses what the *Paint* and *Rectangle* tools place |
| Performance | Frame, tick and editor times, memory, number of entities by type |
| Mods | The mods of the player and their errors; loads them again, also by itself when a file changes |
| Mod editor | Edits the text files of mods in folders and shows the change in the game at once; creates mods, items, blocks and creatures with a first picture |
| Log | The messages of the game, with filters |
| Sprites | The sprite sheets that are loaded |

## Toolbar

- **Pause** (F5) holds the game still, and **Step** (F6) runs a single tick.
- The tools decide what the mouse does in the game: *Select* (drag to move an entity), *Paint*, *Rectangle*, *Create* and *Teleport*.
  With *Paint* and *Rectangle*, the right button picks the block under the mouse.
- **Undo** takes back the last change of blocks.
- The *View* menu shows hitboxes, names, light, blocks that stop the player, and the grids of blocks and chunks over the game.
- *World > Reload resources* loads textures, sounds and texts again without restarting.

The position of the panels is kept in `dev-mod.ini`, in the folder of the game.

## Building

The PC version always contains it. `-DMINICRAFT_DEV_MOD=OFF` leaves it out, and the Android version does so by itself, because the editor
needs a mouse and a keyboard.

## How it is organised

The game never mentions this mod. It offers general interfaces, and the mod uses them:

- `minicraft::Mod` (`src/minicraft/mod`): start, stop and ticks. `DevMod.cpp` registers the mod with a static `ModRegistration`.
- `platform::WindowOverlay` (`src/platform/Window.h`): events, the position of the game in the window and drawing on top of it.
- `runtime::LogListener` (`src/runtime/Logger.h`): the messages of the log.

| Folder | Contents |
| --- | --- |
| `game` | Changes and measures the game. Knows nothing about ImGui |
| `editor` | The window, toolbar, mouse tools and drawings over the game |
| `panels` | One class for each panel |

Changes to the world go through `GameActions`, which runs them between two ticks.
To add a panel, write a class that extends `Panel` and add it to the list in `Editor.cpp`.
