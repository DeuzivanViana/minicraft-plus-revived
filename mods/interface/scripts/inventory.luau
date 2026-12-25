-- What a player carries. In the creative mode, all items of the game are next to it.

local style = require("style")

local function details(ui, item)
	if not item then
		ui:text("Nothing here", {color = style.muted, wrap = true})
		return
	end
	ui:text(item.title, {color = style.title, wrap = true, lines = 3})
	ui:space(4)
	if item.damage then
		ui:text("Damage", {value = item.damage})
	end
	if item.durability then
		local left = math.ceil(item.durability * 100)
		ui:text("Left", {value = `{left}%`, valueColor = if left > 20 then style.good else style.bad})
	end
	if item.count > 1 then
		ui:text("Amount", {value = item.count})
	end
end

local function status(ui, player)
	ui:separator()
	local worn = player.armorItem
	if worn then
		ui:text(worn.title, {icon = worn.name, value = `{math.floor(player.armor * 100 / player.maxArmor)}%`})
	else
		ui:text("No armor", {color = style.muted})
	end
	local effects = player.effects
	if #effects == 0 then
		ui:text("No effects", {color = style.muted})
	end
	for i = 1, math.min(#effects, 2) do
		local effect = effects[i]
		ui:text(effect.title, {color = effect.color, value = string.format("%d:%02d", effect.seconds // 60, effect.seconds % 60)})
	end
end

local function survival(ui, player)
	local items = player:items()
	ui:columns(162, 86)
	local index = ui:grid("bag", style.cells(items, player.slots), 9, 3)
	ui:nextColumn()
	details(ui, items[index])
	ui:endColumns()
	status(ui, player)

	if ui:key("select", "Hold") and ui:activated("bag") and player:hold(index) then
		ui:sound("craft")
		ui:close()
	elseif ui:activated("bag") and player:hold(index) then -- With another key, or touched twice
		ui:close()
	end
	if ui:key("drop-one", "Drop", "drop-stack") then
		player:drop(index)
	elseif ui:pressed("drop-stack") then
		player:drop(index, true)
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
	local index = ui:grid("bag", style.cells(items, player.slots), 6, 4)
	ui:nextColumn()
	local wanted = ui:grid("all", found, 7, 4)
	ui:endColumns()

	local inBag = ui:focused("bag")
	local shown = if inBag then items[index] elseif wanted then ui:describe(found[wanted]) else nil
	ui:text(if shown then shown.title else "Nothing here", {color = style.title, value = if inBag then "Yours" else "All items", valueColor = style.muted})
	ui:remember("search", ui:field("search", {hint = "Search all items", max = 30}))
	if ui:activated("search") then
		ui:focus("all")
	elseif ui:pressed("searcher-bar") then
		ui:focus("search")
	end

	if inBag then
		if ui:key("select", "Hold") and ui:activated("bag") and player:hold(index) then
			ui:close()
		end
		if ui:key("drop-one", "Drop", "drop-stack") then
			player:drop(index)
		elseif ui:pressed("drop-stack") then
			player:drop(index, true)
		end
		if ui:key("D", "Delete") then
			player:delete(index, true)
		end
	else
		ui:key("select", "Take")
		if ui:activated("all") then
			player:take(found[wanted])
		end
		if ui:key("pickup", "Stack") and wanted then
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
