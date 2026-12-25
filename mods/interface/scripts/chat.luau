-- The chat, and the last messages over the game.

local style = require("style")

local chat = {}

local WIDTH = 216 -- Of the messages, in pixels
local ROW = 10
local SECONDS = 8 -- How long a new message stays over the game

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

-- Shows the last lines that have space, with the newest one at the bottom.
local function show(ui, lines, bottom, most)
	if #lines == 0 then
		return
	end
	local first = math.max(1, #lines - most + 1)
	local height = (#lines - first + 1) * ROW + 4
	ui:panel(0, bottom - height, WIDTH, height, 0x000000, 0.55)
	for i = first, #lines do
		ui:text(lines[i].text, lines[i])
	end
end

function chat.recent(ui, player)
	local recent = {}
	for _, message in player:messages(10) do
		if message.age < SECONDS then
			table.insert(recent, message)
		end
	end
	for _, text in player:notifications() do
		table.insert(recent, {text = text, color = style.title})
	end
	if #recent > 0 then
		show(ui, wrap(recent), ui.height - 28, 7)
	end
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

	local bottom = ui.height - 38
	show(ui, wrap(player:messages(40)), bottom, 13)
	ui:at(0, bottom + 1, ui.width, 14)
	local line = ui:field("line", {hint = "Write something", max = 200})

	-- The words are only looked for after the line changed, because there are many items.
	if line ~= ui:recall("line") then
		ui:remember("line", line)
		local found, before = suggestions(ui, player, line)
		ui:remember("word", if found[1] then before .. found[1] else nil)
		ui:remember("words", table.concat(found, "  ", 1, math.min(#found, 6)))
	end
	local words = ui:recall("words") or ""
	if words ~= "" and line ~= "" then
		ui:panel(0, bottom + 14, ui.width, 12, 0x000000, 0.7)
		ui:text(words, {color = style.muted})
	end
	ui:hints(0, -20) -- The buttons of a phone are enough.
	if ui:key("TAB", "Complete") and ui:recall("word") then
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
