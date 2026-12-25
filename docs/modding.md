# Mods

**State:** mods can add items, tiles and recipes with JSON files. Behavior, screens and world generation come in later stages. The reasons
are in the designs of the [foundation](superpowers/specs/2026-12-25-mod-foundation-design.md) and of the
[JSON mods](superpowers/specs/2026-12-25-json-mods-design.md).

The goal is that a mod of the size of Calamity for Terraria is possible, installed by putting its folder in the folder of mods, on PC and
Android, alone and in multiplayer.

| Stage | Contents | State |
| --- | --- | --- |
| 1 | Registries, missing content, guides | done |
| 2 | Folder of mods, `mod.json`, items, tiles and recipes in JSON, screen to turn mods on and off, import button | done |
| 3 | Scripts in Luau: creatures, bosses, items, events | planned |
| 4 | Screens, world generation, rules | planned |

`mods/dev` is something else: a developer tool in C++ that is compiled into the game through `minicraft::Mod`.

## Installing

Put the folder or the `.zip` of a mod into `mods` in the folder of the game, or use Options, Mods, "Import a .zip", which is the way on
Android. The same screen turns mods on and off and shows what is wrong with them. Changes count from the next start of the game.

## Making a mod

[mods/example](../mods/example) has one of each kind of content. Copy it, and change the id. A test loads it, so it always works.

    mod.json       information, required
    items.json     list of items
    tiles.json     list of tiles
    recipes.json   list of recipes
    textures/item/<name>.png   8 x 8 pixels, one for each item
    textures/tile/<name>.png   16 x 16 pixels, one for each tile

File names are in lower case. A field that is not listed here is an error, so that a misspelled one does not go unnoticed.

`mod.json`: `api` (1), `id` (small letters, digits and `-`, up to 32), `name`, `version`, `description` (optional).

Items and tiles have a `name` and an optional `title`, which is what the player sees. Without it, `ruby lamp` is shown as "Ruby Lamp".

| Item `type` | Fields |
| --- | --- |
| `material` | none |
| `food` | `feed` 1 to 10 |
| `armor` | `armor` 1 to 100, how much of the bar it fills; `level` 1 to 10, how much damage each point absorbs (gem armor is 100 and 5) |
| `tool` | `tool` shovel, hoe, sword, pickaxe, axe, bow or claymore; `level` 0 (wood) to 4 (gem); optional `durability` and `attack`, which is added to the damage |
| `tile` | `tile`, what it places; `on`, the tiles on which it can be placed |

| Tile field | Meaning | Default |
| --- | --- | --- |
| `solid` | nobody can walk through it | true |
| `light` | radius of its light, 0 to 15 | 0 |
| `tool` | the only tool that breaks it | anything breaks it |
| `health` | 1 to 1000 | 20 |
| `drops` | list of `item` with `min` and `max` | nothing |
| `leaves` | the tile that takes its place | dirt |
| `behind` | the tile of the game that is seen through its texture | none |

Recipes have `station` (hands, workbench, oven, furnace, anvil, enchanter, loom or dye vat), `makes`, `amount` (default 1) and `needs`, up to 8
items with their amounts. Players know them from the start.

Names of items and tiles are looked up in the mod first, then in the game. Other mods cannot be used yet.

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
- **Multiplayer:** the host runs the mods and sends finished pictures, so guests do not need them. A mod works for guests when it uses the
  player and the level it is given, not `Game::player` stored from before. See [architecture.md](architecture.md#multiplayer).
- **World generation runs on several threads**, and a Luau state belongs to one thread. Each generator needs its own state, and the result may
  only depend on the seed and the position.

## Known gaps

- `TorchTile` saves the id of the tile below it. Ids of mods are not stable, so this has to change before a torch can stand on a tile of a mod.
  Until then the list of tiles that accept torches, fences and signs has none of mods.
- Tiles of mods do not appear in new land.
- `PotionType::valueOf` refuses unknown names. Effects of mods need a way to be kept.
- `Save::writeEntity` uses the name of the C++ class. Entities of mods need to give their own name.
