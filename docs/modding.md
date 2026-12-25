# Mods

**State:** mods can add items, tiles, recipes, creatures and bosses with JSON files, say in Luau scripts what they do, and replace the screens of
the game, with a chat and commands. They can also change new land and the rules, and start events ([modding-world.md](modding-world.md)).
The reasons are in the designs of the
[foundation](superpowers/specs/2026-12-25-mod-foundation-design.md), of the [JSON mods](superpowers/specs/2026-12-25-json-mods-design.md) and
of the [behavior](superpowers/specs/2026-12-25-luau-behavior-design.md). Screens, commands and keys have a guide of their own:
[modding-interface.md](modding-interface.md).

The goal is that a mod of the size of Calamity for Terraria is possible, installed by putting its folder in the folder of mods, on PC and
Android, alone and in multiplayer.

| Stage | Contents | State |
| --- | --- | --- |
| 1 | Registries, missing content, guides | done |
| 2 | Folder of mods, `mod.json`, items, tiles and recipes in JSON, screen to turn mods on and off, import button | done |
| 3 | Scripts in Luau: creatures, bosses, projectiles, items | done |
| 3b | Events of the world, such as an invasion at night | done |
| 4 | Loading again without a restart, screens, status display, keys, menus, chat, commands | done |
| 4b | World generation, rules | done |

`mods/dev` is something else: the Developer Mode, a tool in C++ that is compiled into the PC version through `minicraft::Mod`. Players turn it
on in the same screen. It helps to make mods: F10, Mods shows their errors and can load them again whenever one of their files changes. F10, Mod editor creates a mod,
adds items, blocks and creatures through forms, with a first picture to paint over, and edits the text files. It only writes into mods that
are folders. A mod without content for worlds, such as one with only screens, is loaded again while the world goes on. For others the world is
saved and opened again.

## Installing

Put the folder or the `.zip` of a mod into `mods` in the folder of the game, or use Options, Mods, "Import a .zip", which is the way on
Android. The same screen turns mods on and off and shows what is wrong with them. Changes count when the
player leaves that screen: a world that is open is saved and opened again. "Reload mods" does the same after files were changed.

## Making a mod

[mods/example](../mods/example) has one of each kind of content. Copy it, and change the id. A test loads it, so it always works.

    mod.json       information, required
    items.json     list of items
    tiles.json     list of tiles
    recipes.json   list of recipes
    creatures.json    list of creatures and bosses
    projectiles.json  list of what they and tools shoot
    menus.json        how the menus of the game are arranged
    commands.json     what can be written in the chat after a slash
    scripts/<name>.luau        what creatures, items, screens and commands do
    textures/item/<name>.png   8 x 8 pixels, one for each item
    textures/tile/<name>.png   16 x 16 pixels, one for each tile
    textures/projectile/<name>.png   8 x 8 pixels
    icon.png                   16 x 16 pixels, for the list of mods
    sounds/<name>.wav          what `playSound` plays
    features.json, structures.json, biomes.json   what is added to new land
    rules.json, events.json    rules of the game, and invasions
    lang/<language>.json       translations, like `lang/pt-br.json`
    touch.json                 where the buttons of a phone are
    textures/creature/<name>.png     four pictures side by side: front, back, and two steps to the right

File names are in lower case. A field that is not listed here is an error, so that a misspelled one does not go unnoticed.

`mod.json`: `api` (4; mods with 3 cannot have touch buttons, options, `needs` and what
[modding-world.md](modding-world.md) describes, mods with 2 also no screens, keys, menus and commands, and mods with 1 also no creatures,
projectiles and scripts), `id` (small letters, digits and `-`, up to 32), `name`, `version`, and optionally `description`, `author`,
`interface` and `keys`, see [modding-interface.md](modding-interface.md), `world`, the script that hears what happens in the
world, see [modding-world.md](modding-world.md), and `options` and `needs`:

    "options": [
        {"name": "hard", "title": "Hard mode", "type": "toggle", "default": true},
        {"name": "waves", "title": "Waves", "type": "number", "min": 1, "max": 9, "default": 3},
        {"name": "color", "title": "Color", "type": "choice", "choices": ["red", "blue"]}],
    "needs": [{"id": "library", "version": "1.2"}]

**Options** are shown with the mod in Options, Mods. A script reads them with `mod.option("waves")`, and cannot change them. A change counts at once,
so ask each time. In multiplayer, those of the host count. **Needs** are other mods that have to be there, in this version or a newer one (leave
`version` out for any). They are loaded first, and their items, tiles, creatures and projectiles can be used by their full names, like
`library/crystal`.

**Sounds** are 16 bit PCM with 44100 Hz, mono or stereo, up to 1 MB each, 100 of them and 16 MB together. Guests get them the first time that
they are played.

**Translations** are a list of English texts and what is shown instead: `{"Ruby Crown": "Coroa de Rubi"}`. The titles of items, tiles, creatures, keys and
options, the description of the mod and the help of its commands are found by themselves. Scripts use `mod.text("Hello")`, which returns the same text if
there is no translation. In multiplayer, everybody sees the language of the host. The letters that the game can draw are in `gfx/Font.h`.

Items and tiles have a `name` and an optional `title`, which is what the player sees. Without it, `ruby lamp` is shown as "Ruby Lamp".

| Item `type` | Fields |
| --- | --- |
| `material` | none |
| `food` | `feed` 1 to 10 |
| `armor` | `armor` 1 to 100, how much of the bar it fills; `level` 1 to 10, how much damage each point absorbs (gem armor is 100 and 5) |
| `tool` | `tool` shovel, hoe, sword, pickaxe, axe, bow or claymore; `level` 0 (wood) to 4 (gem); optional `durability` and `attack`, which is added to the damage |
| `tile` | `tile`, what it places; `on`, the tiles on which it can be placed |

A `material` and a `tool` can also have a `script`.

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

Names of items and tiles are looked up in the mod first, then in the game. Those of other mods need their full name and an entry in `needs`. Scripts
can use the full names of items of all mods without it. If that mod is not there, `describe` returns nil, `count` 0, `take` false, and
`give` and `drop` do nothing, so check instead of relying on it. A screen that shows items has to work with those of any mod.

| Creature field | Meaning | Default |
| --- | --- | --- |
| `health` | 1 to 1000000 | required |
| `size` | 16, 32 or 48 pixels. The texture is four times as wide as high | 16 |
| `speed` | 0 to 4 | 1 |
| `touch damage` | hurts players that touch it, twice as much on hard | 0 |
| `boss` | has a bar for its health, never goes away, and only one of its kind lives in a level | false |
| `score` | points for killing it | 50 |
| `drops` | like those of tiles | nothing |
| `spawn` | `levels` (list of sky, surface, caves, dungeon), `chance` 1 to 100, and optionally `time` (day or night). Not for bosses | only scripts create it |
| `script` | what it does | walks at random |

Projectiles have `damage` (default 1), `lifetime` in ticks (up to 1200, default 120) and `through walls` (default false). Shot by a player they
hit creatures, and shot by a creature they hit players.

## Scripts

Scripts are written in [Luau](https://luau.org). The fight against the Ruby King in [mods/example/scripts](../mods/example/scripts) uses most
of what is described here. The game calls these functions, all of which are optional:

| In the script of | Function | When |
| --- | --- | --- |
| a creature | `spawned(self)` | in its first tick, also after a world was opened again |
| | `tick(self)` | 60 times per second. A creature with this function only walks where the script says |
| | `hurt(self, damage, by)` | after it was hurt. `by` is nil if it was not a creature or player |
| | `touched(self, player)` | when a player touches it |
| | `died(self)` | when it dies, before it is gone |
| an item | `use(player, item)` | when the player attacks or works with it. If it returns true, one material or one point of durability is used up |
| a tool | `hit(player, target, damage, item)` | after it hurt a creature |

`item` is the name of the item. Positions are in pixels, and a tile has 16. Levels are numbers: 1 is the sky, 0 the surface, -1 to -3 the
caves, and -4 the dungeon.

Creatures and players:

| | |
| --- | --- |
| `x`, `y`, `level`, `health`, `maxHealth`, `name`, `isPlayer` | cannot be changed directly |
| `direction`, `directionX`, `directionY` | where it looks: up, down, left or right, and the same as -1, 0 or 1 |
| `isValid()` | false after it died or left. Everything else is an error then |
| `distanceTo(other)` | in pixels. Endless if the other is in another level |
| `hurt(amount)`, `heal(amount)` | |
| `nearestPlayer()` | in the same level. Nil if there is none, or in creative mode |
| `shoot(projectile, speedX, speedY)` | up to 16 pixels per tick |
| `shootAround(projectile, count, speed)` | in all directions. Without `speed`, 1 |

Only creatures of the same mod that have a script:

| | |
| --- | --- |
| `moveTowards(other)`, `moveAway(other)`, `stop()` | counts until something else is said |
| `teleport(x, y)` | returns false if there is no land yet |
| `every(ticks)` | true once in this many ticks |
| `remove()` | without dying |
| `data` | what it remembers, also in the save: up to 32 numbers, texts and booleans, 1 KB together. Setting nil forgets one |

Only players: `payStamina(amount)`, which returns false if there is none left, `give(item, amount)` and `notify(text)`.

| `world` | |
| --- | --- |
| `spawn(creature, level, x, y)` | returns the creature, or nil if there is no land, too many creatures or already such a boss |
| `isAlive(creature, level)` | whether at least one of this kind of the mod lives there |
| `creatures(level, x, y, radius)` | list of creatures up to 1000 pixels around, without players |
| `time()` | morning, day, evening or night |
| `playSound(name)` | a file of `sounds` of the mod or of `data/assets/sound`, without its ending. Unknown ones are silent |
| `notifyAll(text)` | |
| `drop(item, level, x, y, amount)` | |

`require("name")` returns what another script of the mod returns, so that creatures can share code. `print` writes to the log. `math`, `string`,
`table`, `bit32` and `utf8` of Luau are there. Other global variables belong to one script and are not saved.

**Limits** of each mod: 32 MB of memory; 250 ms of work in each tick and 1 s to load; 200 scripts of up to 256 KB; 200 living creatures and 500
projectiles, above which `spawn` returns nil and `shoot` returns false; 200 messages, sounds and items in each tick, above which they are left
out.

**Errors:** a script that cannot be loaded turns the whole mod off. An error during the game stops all scripts of that mod until the mods are
loaded again, and the screen Options, Mods tells the file and the line. What the mod added stays in the world, and its creatures stand still.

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
- The line of an entity is kept in `Level::missingEntities`. That of a creature is `mod/name[x:y:health:data:level]`, where `data` is JSON in
  hexadecimal digits.

New kinds of content need the same care, and a test in `tests/ModContentTest.cpp`.

## Rules for the next stages

- **Scripts are hostile.** Each mod has its own `script::Environment`. No access to files, network or processes. Load only source code, never
  bytecode, which can break out of the sandbox. A function of Luau that works long without calling the interrupt, like `string.find`, needs a
  limit of its own.
- **An error in a mod** turns that mod off and tells the player. It does not close the game.
- **The API is in `ModScripts`.** Give scripts numbers and names, never pointers, and check each argument. Count what could flood the game.
- **Archives and paths** of mods have limits of size and cannot point outside the folder of the mod.
- **The API has a version**, which `mod.json` names. Scripts only see the API, never classes of the game.
- **Multiplayer:** the host runs the mods and sends finished pictures, so guests do not need them. A mod works for guests when it uses the
  player and the level it is given, not `Game::player` stored from before. See [architecture.md](architecture.md#multiplayer).
- **World generation runs on several threads**, which read the lists of `ModLand`, so it uses only JSON. A Luau state belongs to one thread. With
  scripts, each generator would need its own state, and the result may only depend on the seed and the position.

## Known gaps

- `TorchTile` saves the id of the tile below it. Ids of mods are not stable, so this has to change before a torch can stand on a tile of a mod.
  Until then the list of tiles that accept torches, fences and signs has none of mods.
- `PotionType::valueOf` refuses unknown names. Effects of mods need a way to be kept.
- Mods have no spawners and cannot change creatures of the game.
- An event is over when the world is closed.
