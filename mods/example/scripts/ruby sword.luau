-- Each swing throws a splinter in the direction in which the player looks.

local SPEED = 4

function use(player)
	if player:payStamina(1) then
		player:shoot("ruby splinter", player.directionX * SPEED, player.directionY * SPEED)
	end
	return false -- Only hits wear the sword, like any other.
end

function hit(player, target, damage)
	if target.name == "example/ruby king" then
		player:heal(1) -- The king's own stones serve whoever dares to come close.
	end
end
