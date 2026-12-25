# Screens, keys and commands of mods

This needs `"api": 3`. [mods/interface](../mods/interface) (Interface+) uses everything that is described here, and its tests use every screen.
[modding.md](modding.md) explains the rest.

    mod.json        "interface": the script with the screens, and "keys"
    menus.json      how the title, pause and options menus are arranged
    commands.json   what can be written in the chat after a slash

## Screens

The script that `interface` names has a function for each screen, `function inventory(ui, player, text)`. It runs 60 times per second and
describes the whole screen each time. Each part answers at once what the player did to it:

```lua
function inventory(ui, player)
	ui:window("Bag", 8, 4, ui.width - 16, 160)
	local names = {}
	for i, item in player:items() do names[i] = {icon = item.name, count = item.count} end
	local index = ui:grid("bag", names, 9, 3)
	if ui:activated("bag") and index then player:hold(index) ui:close() end
end
```

| Function | Shows |
| --- | --- |
| `inventory`, `crafting`, `chest`, `quests`, `achievements` | instead of the screen of the game |
| `hud(ui, player)` | over the game, together with the status display |
| `key(ui, player, name)` | nothing. A key of the mod was pressed, and it can open a screen |
| any other name | a screen of your own, opened with `ui:open(name, text)` |

If several mods show the same screen, the first one in Options, Mods does, and the details of the others say so. If a script fails, the screen
of the game opens. EXIT always closes a screen. All scripts of a mod are shared by all players, so keep what belongs to one player in the screen
(`remember`) or by the name of the player, not in a plain variable.

### Places

The display is at least 288 x 192 pixels, letters are 8 pixels wide, and rows 10 high. Parts are placed one below the other.

| | |
| --- | --- |
| `ui.width`, `ui.height`, `ui.touch`, `ui.typing` | |
| `ui.ticks`, `ui.covered`, `ui.station` | how often this screen was described before; in `hud`, whether a screen is open; in `crafting`, the name of the station or nil |
| `ui:window(title, x, y, width, height)` | a frame. Parts go inside |
| `ui:panel(x, y, width, height, color, opacity)` | a plain area. Parts go inside |
| `ui:at(x, y, width, height)` | parts go here, without drawing anything |
| `ui:columns(2, 1)`, `ui:nextColumn()`, `ui:endColumns()` | columns by weight. `(162, 86)` works like pixels if they fill the place |
| `ui:space(pixels)`, `ui:separator()` | |

### Parts

Parts that the player uses have an `id`, unique in the screen, by which the game remembers what is selected or written. Colors are numbers like
`0xFF8000`.

| | |
| --- | --- |
| `ui:text(text, {color, value, valueColor, icon, wrap, lines, center, shadow, start, startColor})` | `value` is at the right side. `wrap` uses up to `lines` rows. The first `start` letters have `startColor` |
| `ui:bar(part, color)` | `part` is 0 to 1 |
| `ui:icon(item)` | |
| `ui:tabs(id, cells, first)` | returns the number of the open one |
| `ui:grid(id, cells, columns, rows)`, `ui:list(id, cells, rows)` | returns the number of the selected cell, or nil if there are none. Scrolls |
| `ui:button(id, label, {icon})` | returns true when it was pressed |
| `ui:toggle(id, label, first)` | returns whether it is on |
| `ui:field(id, {hint, max})` | returns the text |
| `ui:activated(id)` | ENTER, or a second touch of a selected cell |
| `ui:focused(id)`, `ui:focus(id)`, `ui:select(id, index)`, `ui:setText(id, text)` | |

A cell is the name of an item in grids and a text in lists and tabs, or `{icon, text, value, count, color, valueColor, bar, dim}`, where `{}` is
an empty place.

### Keys and more

| | |
| --- | --- |
| `ui:key(action, label, heldAction)` | a hint at the bottom, a button on phones (up to 4), and true when it was pressed |
| `ui:hints(x, y)` | where the next hint goes |
| `ui:pressed(action)`, `ui:down(action)` | without a hint. Actions are those of Options, Change key bindings, like `drop-one` |
| `ui:remember(name, value)`, `ui:recall(name)` | numbers and texts, until the screen closes |
| `ui:open(name, text)`, `ui:close()`, `ui:sound(name)` | |
| `ui:hide(part)`, `ui:move(part, x, y)` | only in `hud`: held, notifications, score, effects, hearts, armor, stamina, hunger, boss, quests |

### What the game knows

| | |
| --- | --- |
| `ui:recipes()`, `ui:costs(index)`, `ui:craft(index)` | `{name, title, amount, canCraft}` and `{name, title, have, need}` |
| `ui:chestTitle()`, `ui:chestItems()`, `ui:store(index, all)`, `ui:takeOut(index, all)`, `ui:storeSame()` | only in `chest` |
| `ui:quests()` | nil if they are off. `{title, description, completed, unlocked, done, total, quests}` |
| `ui:achievements()` | nil for guests. `{title, description, score, unlocked}` |
| `ui:allItems(search)`, `ui:describe(name)` | names of all items. Slow: keep the result |

Players also have, besides what [modding.md](modding.md#scripts) lists: `stamina`, `maxStamina`, `hunger`, `maxHunger`, `armor`, `maxArmor`,
`armorItem`, `held`, `slots`, `score`, `isHost`, `homeX`, `homeY`, `effects`, and `items()`, `count(name)`, `hold(index)`, `putAway()`,
`drop(index, all)`, `feed(amount)`, `teleport(x, y)`, `messages(count)`, `notifications()`, `commands()`, `submit(text)`, `tell(text)`. An item is
`{name, title, kind, count, index, durability, damage}`. `take(name, all)` and `delete(index, all)` only work in creative mode.

## Keys

    "keys": [{"name": "chat", "key": "T", "title": "Chat"}]

Up to 8. Players can change them like all others. In scripts the action is `mod/name`. The keys work for guests too.

## Menus

    {"pause": [{"title": "World", "entries": ["pause.return", "pause.save"]}]}

`title`, `pause` and `options` have groups. Entries are named by the end of their key in `en-us.json`. Those that are not named go to the end, so
nothing can get lost.

## Commands

    [{"name": "heal", "usage": "[player]", "help": "Fills health", "who": "operators", "cheat": true, "script": "commands"}]

`who` is `everyone`, `operators` (the host, and guests that the host allowed) or `host`. The game checks it. A command with `cheat` does not
work in score mode. The script has a function with the name of the command, `function heal(player, words, text)`. A text that it returns is told to the player,
and `false` shows the usage. `player:submit(text)` sends what a player wrote, a message or a command.

`world` has more for commands: `players()`, `mode()`, `setMode(name)`, `seed()`, `clock()`, `setTime(name)`, `findItem(name)`,
`summon(creature, level, x, y)`, and only in commands of the host `setOperator(player, allowed)` and `kick(player)`.

Whatever players write is hostile: `tonumber("nan")` is a number, and `string.find` needs `true` as its last argument to search plain text.
