-- Recipes that need no station, or those of the station that is used.

local style = require("style")
local T = mod.text -- Finds the words in lang/, or shows these

return function(ui, player)
	local recipes = ui:recipes()
	local search = string.lower(ui:recall("search") or "")
	local onlyPossible = ui:recall("possible") == 1

	-- `shown` has the numbers of the recipes that are left after the search.
	local shown, cells = {}, {}
	for i, recipe in recipes do
		if (recipe.canCraft or not onlyPossible) and string.find(string.lower(recipe.title), search, 1, true) then
			table.insert(shown, i)
			table.insert(cells, {icon = recipe.name, dim = not recipe.canCraft})
		end
	end

	for i = #cells + 1, 28 do -- Places without a recipe keep the look of the grid.
		cells[i] = {}
	end

	ui:columns(130, 118)
	local cell = ui:grid("recipes", cells, 7, 4)
	ui:nextColumn()
	local index = cell and shown[cell]
	if index then
		local recipe = recipes[index]
		ui:text(recipe.title, {color = style.title, wrap = true, lines = 2, value = if recipe.amount > 1 then `x{recipe.amount}` else nil})
		ui:text(string.format(T("You have %d"), player:count(recipe.name)), {color = style.muted})
		ui:space(4)
		for _, cost in ui:costs(index) do
			local enough = cost.have >= cost.need
			ui:text(cost.title, {icon = cost.name, value = `{cost.have}/{cost.need}`, valueColor = if enough then style.good else style.bad})
		end
	else
		ui:text(if #recipes == 0 then T("You know no recipe for this yet") else T("Nothing found"), {color = style.muted, wrap = true})
	end
	ui:endColumns()

	ui:at(16, 108, ui.width - 32, 38)
	ui:separator()
	ui:columns(1, 1)
	ui:remember("search", ui:field("search", {hint = T("Search"), max = 20}))
	ui:nextColumn()
	ui:remember("possible", if ui:toggle("possible", T("Can craft")) then 1 else 0)
	ui:endColumns()
	ui:hints(16, 146)

	ui:key("select", T("Craft"))
	if ui:key("searcher-bar", T("Search")) then
		ui:focus("search")
	elseif ui:activated("search") then
		ui:focus("recipes")
	end
	if ui:activated("recipes") and index and not ui:craft(index) then
		ui:sound("select")
	end
end
