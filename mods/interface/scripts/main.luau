-- The interface: which function shows which screen. The game calls the global functions of this script.

local chatParts = require("chat")
local chestScreen = require("chest")
local crafting_ = require("crafting")
local goals = require("goals")
local inventory_ = require("inventory")
local style = require("style")
local T = mod.text -- Finds the words in lang/, or shows these

-- The window with tabs. `first` is the one that is open at first.
local function window(ui, player, first)
	style.window(ui)
	local quests, achievements = ui:quests(), ui:achievements()
	local tabs = {{id = "inventory", icon = "Chest", text = T("Inventory")}, {id = "crafting", icon = "Workbench", text = T("Crafting")}}
	if quests then
		table.insert(tabs, {id = "quests", icon = "Book", text = T("Quests")})
	end
	if achievements then -- Those of the host are not shown to guests.
		table.insert(tabs, {id = "achievements", icon = "Gem", text = T("Achievements")})
	end
	local start = 1
	for i, tab in tabs do
		if tab.id == first then
			start = i
		end
	end
	local open = tabs[ui:tabs("tabs", tabs, start)].id

	if open == "inventory" then
		inventory_(ui, player)
	elseif open == "crafting" then
		crafting_(ui, player)
	elseif open == "quests" then
		goals.quests(ui, quests)
	else
		goals.achievements(ui, achievements)
	end
	if ui:key("interface/chat", T("Chat")) then
		ui:open("chat")
	end
end

function inventory(ui, player)
	window(ui, player, "inventory")
end

function crafting(ui, player)
	if ui.station then
		style.window(ui, ui.station)
		crafting_(ui, player)
	else
		window(ui, player, "crafting")
	end
end

function quests(ui, player)
	window(ui, player, "quests")
end

function achievements(ui, player)
	window(ui, player, "achievements")
end

function chest(ui, player)
	chestScreen(ui, player)
end

function chat(ui, player, text)
	chatParts.screen(ui, player, text)
end

function key(ui, player, name)
	local slot = tonumber(string.match(name, "^slot%-(%d)$"))
	if slot then
		player:hold(slot)
		return
	end
	ui:open("chat", if name == "command" then "/" else "")
end

-- The first items of the inventory. A key, a click or a finger takes one in the hand, and what was there takes its place.
local QUICK = 6
local function quickBar(ui, player)
	local items, first = player:items(), {}
	for i = 1, math.min(QUICK, #items) do
		first[i] = items[i]
	end
	ui:at((ui.width - QUICK * 18) // 2 + 1, ui.height - 35, QUICK * 18, 18)
	ui:grid("quick", style.cells(first, QUICK), QUICK, 1)
	local tapped = ui:tapped("quick")
	if tapped then
		player:hold(tapped)
	end
end

function hud(ui, player)
	ui:hide("notifications")
	if not ui.covered then
		chatParts.recent(ui, player)
		if mod.option("quick-bar") then
			quickBar(ui, player)
		end
	end
	local held = player.held
	if held and held.durability then
		ui:at(ui.width // 2 - 60, ui.height - 13, 70, 5)
		ui:bar(held.durability, if held.durability > 0.2 then style.good else style.bad)
	end
end
