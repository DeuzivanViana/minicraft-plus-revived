-- The chat, and the last messages over the game.

local style = require("style")
local T = mod.text -- Finds the words in lang/, or shows these

local chat = {}

local LEFT = 4 -- The space between the boxes and the side of the screen
local WIDTH = 216 -- Of the messages, in pixels
local ROW = 10

-- The lines of messages, each with the length of the name at its start.
local function wrap(messages)
	local lines = {}
	for _, message in messages do
		local name = if message.name then `<{message.name}> ` else ""
		for i, line in style.lines(name .. message.text, WIDTH // 8 - 1) do
			table.insert(lines, {
				text = line,
				start = if i == 1 then style.length(name) else 0,
				startColor = message.color,
				color = if message.name then 0xFFFFFF else message.color,
			})
		end
	end
	return lines
end

-- Shows the last lines that have space, with the newest one at the bottom. The space around the text is the same on all sides.
local function show(ui, lines, bottom, left)
	if #lines == 0 then
		return
	end
	local most = (bottom - 8) // ROW
	local first = math.max(1, #lines - most + 1)
	local height = (#lines - first + 1) * ROW + 3
	left = left or LEFT
	ui:panel(left, bottom - height, WIDTH, height, 0x000000, 0.55)
	ui:at(left + 4, bottom - height + 3, WIDTH - 8, height)
	for i = first, #lines do
		ui:text(lines[i].text, lines[i])
	end
end

function chat.recent(ui, player)
	local recent = {}
	for _, message in player:messages(10) do
		if message.age < mod.option("message-seconds") then
			table.insert(recent, message)
		end
	end
	for _, text in player:notifications() do
		table.insert(recent, {text = text, color = style.title})
	end
	local lines = wrap(recent)
	local left = if ui.touch and ui.width > 340 then (ui.width - WIDTH) // 2 else nil -- Next to the stick
	show(ui, table.move(lines, math.max(1, #lines - 6), #lines, 1, {}), ui.height - 40, left) -- Above the quick bar
end

local function startsWith(text, start)
	return string.sub(string.lower(text), 1, #start) == string.lower(start)
end

-- What can be written instead of the last word: commands, players and items.
local function suggestions(ui, player, text)
	if string.sub(text, 1, 1) == "/" and not string.find(text, " ") then
		local found = {}
		for _, command in player:commands() do
			if startsWith("/" .. command.name, text) then
				table.insert(found, "/" .. command.name)
			end
		end
		return found, ""
	end
	local before, word = string.match(text, "^(.*%s)(%S+)$")
	if not word then
		return {}, ""
	end
	local found = {}
	for _, other in world.players() do
		if startsWith(other.name, word) then
			table.insert(found, other.name)
		end
	end
	if startsWith(text, "/give ") and #word > 1 then
		for _, name in ui:allItems(word) do
			if startsWith(name, word) then
				table.insert(found, name)
			end
		end
	end
	return found, before
end

local written = {} -- The last lines of each player, by name

function chat.screen(ui, player, start)
	if ui.ticks == 0 and start ~= "" then
		ui:setText("line", start)
	end
	local history = written[player.name] or {}
	written[player.name] = history

	-- Up and down go through what this player wrote before.
	local place = ui:recall("place") or #history + 1
	local step = (if ui:pressed("cursor-down") then 1 else 0) - (if ui:pressed("cursor-up") then 1 else 0)
	if step ~= 0 and #history > 0 then
		place = math.clamp(place + step, 1, #history + 1)
		ui:setText("line", history[place] or "")
	end
	ui:remember("place", place)

	-- From the bottom: the hearts, what is written, the words for it, and the messages. Nothing touches another box.
	local top = ui.height - 41
	ui:at(LEFT, top, ui.width - 2 * LEFT, 14)
	local line = ui:field("line", {hint = T("Write something"), max = 200})

	-- The words are only looked for after the line changed, because there are many items.
	if line ~= ui:recall("line") then
		ui:remember("line", line)
		local found, before = suggestions(ui, player, line)
		ui:remember("word", if found[1] then before .. found[1] else nil)
		ui:remember("words", table.concat(found, "  ", 1, math.min(#found, 6)))
	end
	local words = ui:recall("words") or ""
	top -= 3
	if words ~= "" and line ~= "" then
		ui:panel(LEFT, top - 13, ui.width - 2 * LEFT, 13, 0x000000, 0.7)
		ui:at(LEFT + 4, top - 10, ui.width - 2 * LEFT - 8, 10)
		ui:text(words, {color = style.muted})
		top -= 16
	end
	show(ui, wrap(player:messages(40)), top)
	ui:hints(0, -20) -- The buttons of a phone are enough.
	if ui:key("TAB", T("Complete")) and ui:recall("word") then
		ui:setText("line", ui:recall("word"))
	end

	if ui:activated("line") then
		if string.find(line, "%S") then
			if history[#history] ~= line then
				table.insert(history, line)
			end
			if #history > 20 then
				table.remove(history, 1)
			end
			player:submit(line)
		end
		ui:close()
	end
end

return chat
