-- The commands. commands.json says who may use them, and the game checks that before it calls a function here.
-- Returning false shows how the command is used, and returning a text shows it to the player.

-- Finds the player whose name is at the start of a text. Names can have spaces, so the longest one that fits wins.
local T = mod.text

local function findPlayer(text)
	local found, rest
	for _, player in world.players() do
		local name = player.name
		local start, after = string.sub(text, 1, #name), string.sub(text, #name + 1, #name + 1)
		if string.lower(start) == string.lower(name) and (after == "" or after == " ") and (not found or #name > #found.name) then
			found, rest = player, string.sub(text, #name + 2)
		end
	end
	return found, rest
end

local function nobody(text)
	return string.format(T("Nobody here is called %s"), text)
end

function help(player, words)
	local lines = {}
	for _, command in player:commands() do
		if not words[1] then
			table.insert(lines, "/" .. command.name)
		elseif command.name == string.gsub(string.lower(words[1]), "^/", "") then
			return `/{command.name} {command.usage}\n{command.help}`
		end
	end
	if words[1] then
		return string.format(T("There is no command %s"), words[1])
	end
	return table.concat(lines, " ") .. "\n" .. T("/help <command> tells more")
end

function list()
	local names = {}
	for i, player in world.players() do
		names[i] = player.name
	end
	return string.format(T("%d playing: %s"), #names, table.concat(names, ", "))
end

function msg(player, words, text)
	local other, message = findPlayer(text)
	if not words[2] then
		return false
	elseif not other then
		return nobody(words[1])
	elseif message == "" then
		return false
	elseif other:hasMuted(player) then
		return string.format(T("%s does not read you"), other.name)
	end
	other:tell(string.format(T("%s to you: %s"), player.name, message))
	if other ~= player then
		player:tell(string.format(T("You to %s: %s"), other.name, message))
	end
end

function give(player, words, text)
	local target, rest = findPlayer(text)
	if not target or rest == "" then
		target, rest = player, text
	end
	local name, amount = string.match(rest, "^(.-)%s+(%d+)$")
	name = name or rest
	if name == "" then
		return false
	end
	local item = world.findItem(name)
	if not item then
		return string.format(T("There is no item %s"), name)
	end
	local count = math.clamp(tonumber(amount) or 1, 1, 100)
	target:give(item, count)
	return string.format(T("%s got %d %s"), target.name, count, item)
end

function time(player, words)
	return if words[1] and world.setTime(string.lower(words[1])) then string.format(T("It is %s now"), T(world.time())) else false
end

function tp(player, words, text)
	local x, y = tonumber(words[1]), tonumber(words[2])
	if x and y then
		if not (math.abs(x) <= 1000000 and math.abs(y) <= 1000000) then -- Also for "nan"
			return T("That is too far away")
		end
		x, y = math.floor(x) * 16 + 8, math.floor(y) * 16 + 8
	elseif words[1] == "home" then
		if player.level ~= 0 then
			return T("Your home is on the surface")
		end
		x, y = player.homeX, player.homeY
	elseif words[1] then
		local other = findPlayer(text)
		if not other then
			return nobody(text)
		elseif other.level ~= player.level then
			return string.format(T("%s is on another level"), other.name)
		end
		x, y = other.x, other.y
	else
		return false
	end
	if not player:teleport(x, y) then
		return T("You cannot leave from here")
	end
end

function heal(player, words, text)
	local target = if words[1] then findPlayer(text) else player
	if not target then
		return nobody(text)
	end
	target:heal(target.maxHealth)
	target:feed(target.maxHunger)
end

function spawn(player, words, text)
	local name, amount = string.match(text, "^(.-)%s+(%d+)$")
	name = name or text
	if name == "" then
		return false
	end
	local count = 0
	for _ = 1, math.clamp(tonumber(amount) or 1, 1, 10) do
		if world.summon(name, player.level, player.x + math.random(-40, 40), player.y + math.random(-40, 40)) then
			count += 1
		end
	end
	return if count > 0 then `{count} {name}` else string.format(T("%s cannot be created here"), name)
end

function mode(player, words)
	local wanted = string.lower(words[1] or "")
	if wanted ~= "survival" and wanted ~= "creative" then
		return false
	end
	world.setMode(wanted)
	return string.format(T("The mode is %s now"), T(world.mode()))
end

function seed()
	return string.format(T("Seed: %s"), world.seed())
end

local function setOperator(words, text, allowed)
	if not words[1] then
		return false
	end
	local target = findPlayer(text)
	if not target then
		return nobody(text)
	elseif target.isHost then
		return T("The host may always use everything")
	end
	world.setOperator(target, allowed)
	target:tell(if allowed then T("You may use all commands now. See /help") else T("You may not use all commands any more"))
	return string.format(if allowed then T("%s may use all commands") else T("%s may not use all commands"), target.name)
end

function allow(player, words, text)
	return setOperator(words, text, true)
end

function deny(player, words, text)
	return setOperator(words, text, false)
end

function kick(player, words, text)
	if not words[1] then
		return false
	end
	local target = findPlayer(text)
	if not target then
		return nobody(text)
	end
	local name = target.name
	return if world.kick(target) then string.format(T("%s was sent away"), name) else T("The host cannot leave like this")
end

function mute(player, words, text)
	if not words[1] then
		return false
	end
	local target = findPlayer(text)
	if not target then
		return nobody(text)
	end
	return if player:mute(target) then string.format(T("You do not read %s any more"), target.name) else T("You cannot mute yourself")
end

function unmute(player, words, text)
	if not words[1] then
		return false
	end
	return if player:unmute(text) then string.format(T("You read %s again"), text) else string.format(T("You did not mute %s"), text)
end
