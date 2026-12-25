# Architecture

## Layers

Each layer only uses the ones below it. Scripts and platform do not know each other.

| Layer | Folder | Contents |
| --- | --- | --- |
| Mods | `mods/dev` | The developer mode, compiled into the PC version and off until the player turns it on |
| Game | `src/minicraft` | Rules, world, screens and saves |
| Scripts | `src/script` | Luau in a sandbox. Nothing else knows Luau |
| Platform | `src/platform` | Window, sound, controllers, network and files of the package, on top of SDL |
| Runtime | `src/runtime` | Strings, collections, JSON, files, threads and memory |

Inside the game, the packages of the Java version use each other in circles (`entity`, `item`, `level`, `core`, `screen`). That is kept on
purpose: the same names and places make it possible to compare both versions. New code should not add to it: put it in its own folder, like
`touch` and `mod`, and let the game know as little of it as possible.

## From start to frame

1. `src/main.cpp` starts the memory, `registerClasses()` and `initializeCoreClasses()`.
2. `Game::main` loads the preferences, the tiles, the biomes, the resources and the mods of the player (`ContentMods`), and starts the mods that
   were compiled into the game.
3. `Initializer::run` repeats: read the input, run the due ticks (60 per second at normal speed), draw.
4. `Updater::tick` runs one tick: the open screen or the world, then the saves that are due.

`Game` holds the global state: `player`, `levels`, `currentLevel` and the open display.

## Content

| What | Where it is listed | Name in the saves |
| --- | --- | --- |
| Tiles | `Tiles` | name in upper case |
| Items | `Items` | name, and `_` with the amount or durability |
| Entities | `EntityRegistry` creates them for the loader | name of the class |
| Recipes | `Recipes`, one list for each station; `data/resources/recipes.json` says when they are unlocked | product and costs |
| Biomes | `Biomes`, one collection for each level | not saved |

To add a creature or furniture that is saved: write the class, add it to `ClassRegistry.cpp` and `EntityRegistry.cpp`, and write what is
particular to it in `Save::writeEntity` and `Load::loadEntity`.

## World

A `Level` has a `ChunkManager` with chunks of 64 x 64 tiles, each tile with an id and a number of data. `ChunkGenerator` creates chunks on
worker threads from the seed and the position alone. The game thread puts them in place and links the stairs between levels. Until the area
around the player is ready, `ChunkWaitDisplay` covers the screen.

## Saves

`Save` copies the data on the game thread. `SaveWriter` writes it on another thread to new files, which replace the old ones when complete.
Only changed chunks are written. `Load` reads worlds since 1.9.2, and `LegacyLoad` the older ones, whose format never changes again.

Damaged files make `Load` throw, and `LoadingDisplay` shows it as a message. Content of mods that are not installed is kept, see
[modding.md](modding.md#missing-content).

## Multiplayer

The host runs the only game. A guest sends its actions, text and taps, and receives finished pictures and sounds. So worlds cannot diverge,
and menus and mods work without code of their own.

| Part | Where |
| --- | --- |
| TLS 1.3 with a key made from the code of the game, only for local addresses | `platform/SecureConnection` |
| Messages, their limits, and the pictures packed with zstd | `multiplayer/Message`, `multiplayer/FrameCodec` |
| The actions that a guest may use | `multiplayer/Actions` |
| The guests of a game that is open to the network | `multiplayer/Host`, `multiplayer/Guest` |
| The side of the guest | `multiplayer/Client`, `screen/RemoteGameDisplay` |

The game was written for one player, in global variables such as `Game::player`. While the host runs or draws for a guest, `PlayerScope` puts
the values of that guest into them. Nothing of this runs in a game that is not open to the network. Everything happens on the game thread.

## Mods and scripts

| Part | Where |
| --- | --- |
| Reads and checks the files of a mod and registers its content | `mod/ContentMod` |
| Runs scripts with limits of memory and time, and passes plain values | `script/Environment` |
| The API of the scripts, and what happens when one fails | `mod/script/ModScripts` |
| What exists in the world | `mod/ModCreature`, `mod/ModProjectile`, `mod/ScriptedItem`, `mod/ModTile` |

| Screens and the status display that scripts describe | `mod/ui/ModUi` (the parts), `mod/ui/ModScreen`, `mod/ui/ModInterface` (which mod shows what) |
| Veins, structures and biomes in new land (called by `LevelGen` and `Level::linkChunk`) | `mod/ModLand` |
| Rules and invasions of mods | `mod/ModRules`, `mod/ModEvent` |
| What a world remembers for players and mods, in its file `mods.json` | `mod/WorldNotes` |
| Chat and commands | `mod/chat/Chat` |
| What scripts can do with screens, players and commands | `mod/script/UiApi`, `mod/script/PlayerApi`, `mod/script/ChatApi` |

A script describes a screen anew in each tick, and `ModUi` records what has to be drawn. So drawing never waits for a script, and the screens
of guests are ordinary pictures. What belongs to one player, such as the messages, is in `mod/ui/PlayerInterface`. When a script fails, the
screen of the game opens instead.

A script knows a creature only by its `eid`, which is looked up at each use. So scripts cannot reach memory that is gone, and the garbage
collector does not have to look into Luau. Everything happens on the game thread.

## Loading mods again

`ContentMods::reloadAll` takes everything of mods out of the lists of the game and loads the mods as their files are now. A world is full of
their content, so `ModReload` saves it, closes it, and opens it again after that. If the save fails, nothing changes. A single mod
without content for worlds is replaced in place, and its open screens start again. Mods that were compiled
into the game (`mod/Mod.h`) only have to be started and stopped.

## Tests

| File | Protects |
| --- | --- |
| `WorldGenerationTest` | The land that a seed creates |
| `RenderingTest` | Frames and light |
| `SaveTest` | The bytes of the saves, and interrupted or failed saves |
| `RobustnessTest` | Damaged and hostile files |
| `JsonModTest` | Mods in the folder `mods`, also damaged ones |
| `ModPartsTest` | Sounds, options, needs and languages of mods |
| `ModLandTest`, `ModWorldTest` | New land, rules, events and scripts of worlds |
| `ModEditorTest` | What the Mod editor of the Developer Mode writes into mods |
| `ModReloadTest` | Loading mods again, also with a world open, and turning compiled mods on and off |
| `ScriptTest` | The sandbox: endless loops, memory, forbidden functions |
| `ScriptedModTest` | Creatures, projectiles, items and the API of scripts, and the whole fight against the Ruby King |
| `InterfaceTest`, `ChatTest` | The parts of screens, keys, menus, messages and commands of mods |
| `InterfaceModTest` | Interface+ in `mods/interface`, as a player uses it |
| `ModContentTest` | Worlds whose mods are gone, and the registries |
| `PlayTest`, `TouchTest`, `ChunkWaitTest` | Playing at random, the phone controls, waiting for land |
| `ConnectionTest`, `MessageTest` | The encrypted connection, and damaged or hostile messages |
| `MultiplayerTest` | Several players in one world |
| `CheckLayers.cmake` | The layers above |
