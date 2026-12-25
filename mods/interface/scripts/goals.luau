-- Quests and achievements: a list, and what the selected one is about.

local style = require("style")
local T = mod.text -- Finds the words in lang/, or shows these

local goals = {}

local function progress(ui, goal)
	if goal.completed then
		ui:text(T("Completed"), {color = style.good})
	elseif goal.total > 1 then
		ui:text(T("Progress"), {value = `{goal.done}/{goal.total}`})
		ui:bar(goal.done / goal.total)
	end
end

function goals.quests(ui, all)
	local shown, rows = {}, {}
	for _, series in all do
		if series.unlocked or series.completed then
			table.insert(shown, series)
			table.insert(rows, {text = series.title, color = if series.completed then style.good else style.title})
			for _, quest in series.quests do
				if quest.unlocked or quest.completed then
					table.insert(shown, quest)
					table.insert(rows, {text = " " .. quest.title, color = if quest.completed then style.good else nil})
				end
			end
		end
	end
	if #rows == 0 then
		ui:text(T("No quests yet"), {color = style.muted})
		return
	end
	ui:columns(3, 2)
	local quest = shown[ui:list("quests", rows, 11)]
	ui:nextColumn()
	ui:text(quest.title, {color = style.title, wrap = true, lines = 3})
	ui:text(quest.description, {wrap = true, lines = 6})
	ui:space(4)
	progress(ui, quest)
	ui:endColumns()
end

function goals.achievements(ui, all)
	local rows, score, unlocked = {}, 0, 0
	for i, achievement in all do
		rows[i] = {text = achievement.title, color = if achievement.unlocked then style.good else style.muted}
		if achievement.unlocked then
			score += achievement.score
			unlocked += 1
		end
	end
	ui:columns(3, 2)
	local achievement = all[ui:list("achievements", rows, 11)]
	ui:nextColumn()
	if achievement then
		ui:text(achievement.title, {color = style.title, wrap = true, lines = 3})
		ui:text(achievement.description, {wrap = true, lines = 5})
		ui:space(4)
		ui:text(T("Score"), {value = achievement.score})
	end
	ui:endColumns()
	ui:hints(16, 146)
	ui:at(16, 146, ui.width - 32, 10)
	ui:text("", {value = `{unlocked}/{#all}  {T("Score")} {score}`, valueColor = style.good})
end

return goals
