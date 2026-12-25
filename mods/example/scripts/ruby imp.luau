-- Walks around, and runs to players that come near.

function tick(self)
	local player = self:nearestPlayer()
	if player and self:distanceTo(player) < 80 then
		self:moveTowards(player)
	elseif self:every(120) then
		self:stop()
	end
end
