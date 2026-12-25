-- What a player carries. In the creative mode, all items of the game are next to it.

local style = require("style")
local T = mod.text -- Finds the words in lang/, or shows these

local function details(ui, item)
	if not item then
		ui:text(T("Nothing here"), {color = style.muted, wrap = true})
		return
	end
	ui:text(item.title, {color = style.title, wrap = true, lines = 3})
	ui:space(4)
	if item.damage then
		ui:text(T("Damage"), {value = item.damage})
	end
	if item.durability then
		local left = math.ceil(item.durability * 100)
		ui:text(T("Left"), {value = `{left}%`, valueColor = if left > 20 then style.good else style.bad})
	end
	if item.count > 1 then
		ui:text(T("Amount"), {value = item.count})
	end
end

-- Moves what was dragged. Everything is checked again by the game, because the items can change at any time.
local function move(ui, player, items, drop)
	local index, place = drop.index, drop.toIndex or 0
	if drop.from == "bag" then
		if drop.to == "bag" then
			player:swap(index, math.min(place, #items))
		elseif drop.to == "hand" then
			player:hold(index)
		elseif drop.to == "armor" then
			if not player:wear(index) then
				return
			end
		elseif drop.to == "all" then
			player:delete(index, not drop.one)
		else
			player:drop(index, not drop.one)
		end
	elseif drop.from == "hand" then
		if drop.to == nil then
			player:drop("held")
		elseif items[place] then
			player:hold(place)
		else
			player:putAway()
		end
	elseif drop.from == "armor" and drop.to then
		if not (items[place] and player:wear(place)) then
			player:takeOff()
		end
	elseif drop.from == "all" and drop.to == "bag" then
		return -- The caller knows its name.
	else
		return
	end
	ui:sound("craft")
end

-- What is in the hand and what is worn, both ready for dragging
local function worn(ui, player)
	local held, armor = player.held, player.armorItem
	ui:slot("hand", if held then {icon = held.name, count = held.count, bar = held.durability} else nil, if held then held.title else T("Hand"))
	ui:nextColumn()
	local left = player.armor / player.maxArmor
	ui:slot("armor", if armor then {icon = armor.name, bar = left} else nil, if armor then `{math.floor(left * 100)}%` else T("Armor"))
end

local function actions(ui, player, items, index)
	local item = items[index]
	local wears = item and item.kind == "armor"
	if ui:key("select", T("Hold")) and ui:activated("bag") and player:hold(index) then
		ui:sound("craft")
		ui:close()
	elseif ui:activated("bag") and player:hold(index) then -- With another key, or touched twice
		ui:close()
	end
	if ui:key("drop-one", T("Drop"), "drop-stack") then
		player:drop(index)
	elseif ui:pressed("drop-stack") then
		player:drop(index, true)
	end
	if wears and ui:key("pickup", T("Wear")) then
		player:wear(index)
	end
	local clicked = ui:tapped("bag", "right")
	if clicked and items[clicked] then
		if items[clicked].kind == "armor" then
			player:wear(clicked)
		else
			player:hold(clicked)
		end
	end
	if ui:activated("hand") then
		player:putAway()
	elseif ui:activated("armor") then
		player:takeOff()
	end
end

local function survival(ui, player)
	local items = player:items()
	ui:columns(162, 86)
	local index = ui:grid("bag", style.cells(items, player.slots, 6), 9, 3, {drag = true})
	ui:nextColumn()
	details(ui, items[index])
	ui:endColumns()
	ui:separator()

	ui:columns(94, 70, 76)
	worn(ui, player)
	ui:nextColumn()
	ui:space(2)
	if ui:button("sort", T("Sort")) then
		player:sort("kind")
	end
	ui:endColumns()
	for i = 1, math.min(#player.effects, 2) do
		local effect = player.effects[i]
		ui:text(effect.title, {color = effect.color, value = string.format("%d:%02d", effect.seconds // 60, effect.seconds % 60)})
	end

	local drop = ui:dropped()
	if drop then
		move(ui, player, items, drop)
	else
		actions(ui, player, items, index)
	end
end

-- The names of all items for each search. Searching is slow, so what was found is kept.
local searches, amount = {}, 0

local function find(ui, text)
	if not searches[text] then
		if amount > 50 then
			searches, amount = {}, 0
		end
		searches[text] = ui:allItems(text)
		amount += 1
	end
	return searches[text]
end

local function creative(ui, player)
	local items = player:items()
	local found = find(ui, ui:recall("search") or "")
	ui:columns(108, 144)
	local index = ui:grid("bag", style.cells(items, player.slots, 6), 6, 4, {drag = true})
	ui:nextColumn()
	local wanted = ui:grid("all", found, 7, 4, {drag = true})
	ui:endColumns()

	local inBag = ui:focused("bag")
	local shown = if inBag then items[index] elseif wanted then ui:describe(found[wanted]) else nil
	ui:text(if shown then shown.title else T("Nothing here"), {color = style.title, value = if inBag then T("Yours") else T("All items"), valueColor = style.muted})
	ui:remember("search", ui:field("search", {hint = T("Search all items"), max = 30}))
	if ui:activated("search") then
		ui:focus("all")
	elseif ui:pressed("searcher-bar") then
		ui:focus("search")
	end

	local drop = ui:dropped()
	if drop then
		if drop.from == "all" and drop.to == "bag" then
			player:take(found[drop.index], not drop.one)
		end
		move(ui, player, items, drop)
	elseif ui:tapped("all", "right") then
		player:take(found[ui:tapped("all", "right")], true)
	end
	if inBag then
		if not drop then
			actions(ui, player, items, index)
		end
		if ui:key("D", T("Delete")) then
			player:delete(index, true)
		end
	else
		ui:key("select", T("Take"))
		if ui:activated("all") then
			player:take(found[wanted])
		end
		if ui:key("pickup", T("Stack")) and wanted then
			player:take(found[wanted], true)
		end
	end
end

return function(ui, player)
	if world.mode() == "creative" then
		creative(ui, player)
	else
		survival(ui, player)
	end
end
