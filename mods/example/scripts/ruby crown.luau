-- Calls the king. An item is used up when "use" returns true.

function use(player)
	if player.level ~= 0 or world.time() ~= "night" then
		player:notify(mod.text("The crown only works at night, on the surface."))
		return false
	end
	if not world.spawn("ruby king", player.level, player.x, player.y - 80) then
		player:notify(mod.text("The king is already here."))
		return false
	end
	return true
end
