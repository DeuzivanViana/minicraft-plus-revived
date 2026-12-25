-- A chest next to what the player carries.

local style = require("style")

return function(ui, player)
	style.window(ui)
	local mine, stored = player:items(), ui:chestItems()
	ui:columns(1, 1)
	ui:text("Yours", {color = style.title, value = `{#mine}/{player.slots}`, valueColor = style.muted})
	local from = ui:grid("mine", style.cells(mine, player.slots), 7, 4)
	ui:nextColumn()
	ui:text(ui:chestTitle(), {color = style.title, value = #stored, valueColor = style.muted})
	local to = ui:grid("stored", style.cells(stored, player.slots), 7, 4)
	ui:endColumns()

	local storing = ui:focused("mine")
	local item = if storing then mine[from] else stored[to]
	ui:separator()
	ui:text(if item then item.title else "Nothing here", {color = if item then style.title else style.muted, value = if item and item.count > 1 then item.count else nil})

	local function move(all)
		if storing then
			return ui:store(from, all)
		end
		return ui:takeOut(to, all)
	end
	ui:key("select", if storing then "Store" else "Take")
	if ui:activated("mine") or ui:activated("stored") then
		move(true)
	end
	if ui:key("drop-one", "One") then
		move(false)
	end
	if ui:key("pickup", "Store same") then
		ui:storeSame()
	end
end
