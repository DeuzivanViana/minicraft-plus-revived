-- Waits, and runs to players that come near. In a raid it comes from far away.

function tick(self)
	local player = self:nearestPlayer()
	local sight = world.event() and 400 or 80
	if player and self:distanceTo(player) < sight then
		self:moveTowards(player)
	elseif self:every(120) then
		self:stop()
	end
end
