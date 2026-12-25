-- A chest next to what the player carries.

local style = require("style")
local T = mod.text -- Finds the words in lang/, or shows these

return function(ui, player)
	style.window(ui)
	local mine, stored = player:items(), ui:chestItems()
	ui:columns(1, 1)
	ui:text(T("Yours"), {color = style.title, value = `{#mine}/{player.slots}`, valueColor = style.muted})
	local from = ui:grid("mine", style.cells(mine, player.slots), 7, 4, {drag = true})
	ui:nextColumn()
	ui:text(ui:chestTitle(), {color = style.title, value = #stored, valueColor = style.muted})
	local to = ui:grid("stored", style.cells(stored, player.slots), 7, 4, {drag = true})
	ui:endColumns()

	local storing = ui:focused("mine")
	local item = if storing then mine[from] else stored[to]
	ui:separator()
	ui:text(if item then item.title else T("Nothing here"), {color = if item then style.title else style.muted, value = if item and item.count > 1 then item.count else nil})

	local function move(all)
		if storing then
			return ui:store(from, all)
		end
		return ui:takeOut(to, all)
	end
	local drop = ui:dropped()
	if drop and drop.to ~= drop.from then
		if drop.from == "mine" then
			if drop.to then
				ui:store(drop.index, not drop.one)
			else
				player:drop(drop.index, not drop.one)
			end
		elseif drop.to then
			ui:takeOut(drop.index, not drop.one)
		end
	elseif drop and drop.from == "mine" then
		player:swap(drop.index, math.min(drop.toIndex or #mine, #mine))
	end
	local one, back = ui:tapped("mine", "right"), ui:tapped("stored", "right")
	if one then
		ui:store(one)
	elseif back then
		ui:takeOut(back)
	end
	ui:key("select", if storing then T("Store") else T("Take"))
	if ui:activated("mine") or ui:activated("stored") then
		move(true)
	end
	if ui:key("drop-one", T("One")) then
		move(false)
	end
	if ui:key("pickup", T("Store same")) then
		ui:storeSame()
	end
end
