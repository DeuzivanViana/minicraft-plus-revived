-- Attacks that several creatures share. Other scripts get them with require("attacks").

local attacks = {}

-- Shoots straight at somebody.
function attacks.aim(self, projectile, target, speed)
	local distance = self:distanceTo(target)
	if distance > 0 then
		self:shoot(projectile, (target.x - self.x) / distance * speed, (target.y - self.y) / distance * speed)
	end
end

-- Shoots three times: at somebody, and a little to both sides.
function attacks.fan(self, projectile, target, speed)
	local angle = math.atan2(target.y - self.y, target.x - self.x)
	for side = -1, 1 do
		self:shoot(projectile, math.cos(angle + side * 0.3) * speed, math.sin(angle + side * 0.3) * speed)
	end
end

return attacks
