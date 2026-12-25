-- A boss with two phases. Its numbers, such as the health, are in creatures.json.

local attacks = require("attacks")

local PHASE_TWO = 0.5 -- The part of the health at which it gets angry

function spawned(self)
	-- This also runs when a world is opened again. "data" is saved, so it tells both cases apart.
	if not self.data.phase then
		self.data.phase = 1
		world.notifyAll(mod.text("The Ruby King has come!"))
		world.playSound("ruby") -- sounds/ruby.wav
	end
end

function tick(self)
	local player = self:nearestPlayer()
	if not player then
		self:stop()
		return
	end

	self:moveTowards(player)
	if self:distanceTo(player) > 240 then -- Nobody runs away from the king.
		self:teleport(player.x, player.y - 120)
	end

	if self.data.phase == 1 then
		if self:every(120) then
			attacks.fan(self, "ruby shard", player, 1.5)
		end
	else
		if self:every(150) then
			self:shootAround("ruby shard", 12, 1)
		end
		if self:every(100) then
			attacks.aim(self, "ruby shard", player, 2.5)
		end
	end
end

function hurt(self)
	if self.data.phase == 1 and self.health < self.maxHealth * PHASE_TWO then
		self.data.phase = 2
		world.notifyAll(mod.text("The Ruby King is angry!"))
		world.playSound("bossdeath")
		for i = 1, mod.option("imps") do -- The player decides it in Options, Mods.
			world.spawn("ruby imp", self.level, self.x - 48 + i * 24, self.y)
		end
	end
end

function died(self)
	world.notifyAll(mod.text("The Ruby King was defeated!"))
end
