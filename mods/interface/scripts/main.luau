-- The interface: which function shows which screen. The game calls the global functions of this script.

local chatParts = require("chat")
local chestScreen = require("chest")
local crafting_ = require("crafting")
local goals = require("goals")
local inventory_ = require("inventory")
local style = require("style")

-- The window with tabs. `first` is the one that is open at first.
local function window(ui, player, first)
	style.window(ui)
	local quests, achievements = ui:quests(), ui:achievements()
	local tabs = {{id = "inventory", icon = "Chest", text = "Inventory"}, {id = "crafting", icon = "Workbench", text = "Crafting"}}
	if quests then
		table.insert(tabs, {id = "quests", icon = "Book", text = "Quests"})
	end
	if achievements then -- Those of the host are not shown to guests.
		table.insert(tabs, {id = "achievements", icon = "Gem", text = "Achievements"})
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
	if ui:key("interface/chat", "Chat") then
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
	ui:open("chat", if name == "command" then "/" else "")
end

function hud(ui, player)
	ui:hide("notifications")
	if not ui.covered then
		chatParts.recent(ui, player)
	end
	local held = player.held
	if held and held.durability then
		ui:at(ui.width // 2 - 60, ui.height - 13, 70, 5)
		ui:bar(held.durability, if held.durability > 0.2 then style.good else style.bad)
	end
end
