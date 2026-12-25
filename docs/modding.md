# Mods

**State:** players cannot install mods yet. Only the foundation exists. This guide has the decisions that the next stages have to follow. The
reasons are in the [design](superpowers/specs/2026-12-25-mod-foundation-design.md).

The goal is that a mod of the size of Calamity for Terraria is possible, installed by putting its folder in the folder of mods, on PC and
Android, alone and in multiplayer.

| Stage | Contents | State |
| --- | --- | --- |
| 1 | Registries, missing content, guides | done |
| 2 | Folder of mods, `mod.json`, items, tiles and recipes in JSON, screen to turn mods on and off, import button on Android | planned |
| 3 | Scripts in Luau: creatures, bosses, items, events | planned |
| 4 | Screens, world generation, rules | planned |

`mods/dev` is something else: a developer tool in C++ that is compiled into the game through `minicraft::Mod`.

## Names

Content of a mod is called `mod/name`, like `calamity/aerite ore`: letters without accents, digits, spaces and `-`, with one slash, up to 100
characters. Upper and lower case are the same for tiles and items. `ContentName` checks it. Names of the game itself have no slash.

## Registering

`Tiles::add(tile)`, `Items::add(item)` and `EntityRegistry::add(name, factory)` add content and refuse invalid and repeated names. Call them on
the game thread, after the content of the game exists and before a world is open.

## Missing content

A world can be opened without its mods. Nothing is lost, and it is complete again when the mod is back:

- A tile becomes a `MissingTile`: solid, unbreakable, with the texture for missing images.
- An item becomes a `MissingItem`: it does nothing and does not stack. Worn armor goes to the inventory.
- The line of an entity is kept in `Level::missingEntities`.

New kinds of content need the same care, and a test in `tests/ModContentTest.cpp`.

## Rules for the next stages

- **Scripts are hostile.** Each mod gets its own sandboxed Luau environment with a limit of memory and of time per call. No access to files,
  network or processes. Load only source code, never bytecode, which can break out of the sandbox.
- **An error in a mod** turns that mod off and tells the player. It does not close the game.
- **Archives and paths** of mods have limits of size and cannot point outside the folder of the mod.
- **The API has a version**, which `mod.json` names. Scripts only see the API, never classes of the game.
- **Multiplayer:** the server runs the logic of mods, and the client draws and sends actions. Both compare names and versions of mods when
  connecting. Send names, never ids of tiles.
- **World generation runs on several threads**, and a Luau state belongs to one thread. Each generator needs its own state, and the result may
  only depend on the seed and the position.

## Known gaps

- `TorchTile` saves the id of the tile below it. Ids of mods are not stable, so this has to change before a torch can stand on a tile of a mod.
- `PotionType::valueOf` refuses unknown names. Effects of mods need a way to be kept.
- `Save::writeEntity` uses the name of the C++ class. Entities of mods need to give their own name.
