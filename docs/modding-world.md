# Land, rules and events of mods

All of this needs `"api": 4` in `mod.json`. [mods/example](../mods/example) has a vein of ruby ore, a shrine, a field of blooms and a raid.

## New land

Three files describe what is added to land when it is created. Land that exists never changes, so walk to a new place or start a new world to
see it. The result depends only on the seed, on the mod and on the place, and the land around it is the same as without the mod. A chunk has 64 x 64
tiles. Levels are `sky`, `surface`, `iron`, `gold`, `gem` and `dungeon`. Stairs cannot be used or replaced, because they connect the levels.

`features.json` has veins and groups of tiles:

    [{"name": "ruby vein", "tile": "ruby ore", "levels": ["gold", "gem"], "replaces": ["rock"], "amount": 4, "size": 7}]

| Field | Meaning | Default |
| --- | --- | --- |
| `tile`, `levels`, `replaces` | what, where, and which tiles become it | required |
| `amount` | how many groups in each chunk, 1 to 100 | 1 |
| `size` | the most tiles in a group, 1 to 100 | 1 |
| `chance` | how many percent of the chunks have them | 100 |
| `biomes` | only where one of these biomes is, on the surface | everywhere |

`structures.json` has small buildings, up to 32 x 32 tiles. `rows` is a drawing of it, in which each character is explained in `tiles` or `objects`.
A space leaves the land as it is:

    [{"name": "hut", "levels": ["surface"], "chance": 8, "on": ["grass", "tree"],
      "tiles": {"#": "Wood Wall", ".": "Wood Planks"},
      "objects": {"C": {"tile": "Wood Planks", "chest": [{"item": "Gem", "min": 1, "max": 3}]},
                  "L": {"tile": "Wood Planks", "furniture": "Lantern"},
                  "G": {"tile": "Wood Planks", "creature": "guard"}},
      "rows": ["#####",
               "#C.L#",
               "#.G.#",
               "##.##"]}]

`chance` is the percentage of the chunks that have one. `on` lists the tiles on which it can stand. Without it, that is everything except water, lava
and holes. Where there is no room, there is none. `biomes` is like above. Creatures go away like others do when the players are far, unless
they are bosses.

`biomes.json` adds kinds of land to the surface:

    [{"name": "ruby field", "temperature": 15, "humidity": 20, "height": 0, "share": 40, "ground": "grass",
      "parts": [{"tile": "ruby bloom", "percent": 12, "patches": "small"}, {"tile": "tree", "percent": 8}]}]

A place gets the biome that is nearest to its `temperature`, `humidity` and `height`, each from -100 to 100 (default 0). The desert of the game has 30,
-60 and 0, and the forest -10, 50 and 0. Not the middle but the ends are rare. `share` makes a biome smaller or larger, 1 to 300, where 100 is like most
of the game. `parts` are mixed into the `ground`: about `percent` of the tiles, spread (`none`) or in `small`, `medium` or `large` patches. New biomes
have no stairs, so do not let them cover everything. Biomes of the game are named `Surface`, `Desert`, `Forest`, `Ocean`, `River`, `RiverBank` and `Rock`.

## Rules

`rules.json` changes rules while the mod is on. The numbers are percent of the original game.

| Rule | Limits | Default |
| --- | --- | --- |
| `day length` | 25 to 1000 | 100 |
| `hunger`, how fast it comes | 0 to 500 | 100 |
| `damage to players`, except by hunger | 0 to 1000 | 100 |
| `damage by players` | 10 to 1000 | 100 |
| `creature limit`, how many live in a level | 0 to 300 | 100 |
| `explosions break tiles` | true or false | true |
| `keep items`, after a player died | true or false | false |

The percentages of several mods are multiplied, within these limits. For the other rules, a mod that changes one wins.

## Events

`events.json` describes creatures of the mod that come in waves around the players of a level. There is only one event at a time.

    [{"name": "ruby raid", "title": "The Ruby Raid", "level": "surface", "time": "night", "chance": 20, "seconds": 240,
      "waves": [{"creatures": {"ruby imp": 4}}, {"creatures": {"ruby imp": 9}}],
      "prize": [{"item": "ruby", "min": 8, "max": 12}]}]

`time` (morning, day, evening or night) and `chance` in percent say when it starts by itself, but not before the first night is over. Without them, only
scripts start it. A wave has up to 60 creatures, and the next one comes when nobody is left. Each player in the level gets the `prize` after the last
wave. The event is lost, and its creatures go, after `seconds` (10 to 3600, default 300), or when nobody was in the level for half a minute. A bar shows how
many are left. An event is over when the world is closed. Creatures only appear on
land where they can stand, so an event on the open sea waits for the player to come ashore, until its time is over.

## The script of the world

`"world": "main"` in `mod.json` names a script that hears what happens. All functions are optional:

| Function | When |
| --- | --- |
| `opened()` | the world was opened |
| `tick()` | 60 times per second |
| `timeChanged(time)` | morning, day, evening or night begins |
| `playerJoined(player)`, `playerDied(player)` | |
| `creatureDied(creature)` | any creature, also of the game, before it is gone |
| `eventStarted(name)`, `eventEnded(name, won)` | of any mod, with the full name like `example/ruby raid` |

All scripts of the mod can use:

| `world` | |
| --- | --- |
| `startEvent(name)` | returns false if there is already an event or nobody is in its level |
| `stopEvent()` | the event is lost |
| `event()` | nil, or a table with `name`, `title`, `wave`, `waves`, `left` (creatures) and `seconds` |
| `set(key, value)`, `get(key)` | what the mod remembers with the world: up to 64 numbers, texts and booleans, 4 KB together. Setting nil forgets one |
