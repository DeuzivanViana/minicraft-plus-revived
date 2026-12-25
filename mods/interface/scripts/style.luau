-- Colors and small things that all screens share.

local style = {
	title = 0xFFFF00,
	muted = 0xA0A0A0,
	good = 0x50DC50,
	bad = 0xE66464,
}

-- The place of the window. The status display below it stays visible.
function style.window(ui, title)
	ui:window(title or "", 8, 4, ui.width - 16, 160)
end

-- The cells of a grid for a list of items, and empty ones up to a number. The first ones can be marked, for the quick bar.
function style.cells(items, slots, marked)
	local cells = {}
	for i, item in items do
		cells[i] = {icon = item.name, count = item.count, bar = item.durability}
	end
	for i = #cells + 1, slots or 0 do
		cells[i] = {}
	end
	for i = 1, math.min(marked or 0, #cells) do
		cells[i].mark = true
	end
	return cells
end

function style.length(text)
	return utf8.len(text) or #text
end

local function sub(text, first, last)
	local from, to = utf8.offset(text, first), utf8.offset(text, last + 1)
	return if from then string.sub(text, from, if to then to - 1 else -1) else ""
end

-- Breaks a text into lines of so many letters, between words if possible.
function style.lines(text, width)
	local lines, line = {}, ""
	for word in string.gmatch(text, "%S+") do
		while style.length(word) > width do
			if line ~= "" then
				table.insert(lines, line)
				line = ""
			end
			table.insert(lines, sub(word, 1, width))
			word = sub(word, width + 1, style.length(word))
		end
		if line == "" then
			line = word
		elseif style.length(line) + 1 + style.length(word) <= width then
			line ..= " " .. word
		else
			table.insert(lines, line)
			line = word
		end
	end
	if line ~= "" then
		table.insert(lines, line)
	end
	return lines
end

return style
