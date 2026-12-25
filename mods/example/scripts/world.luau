-- What happens in the world. mod.json names this script in "world".

local T = mod.text

-- The command /raid
function raid(player, words)
	if not world.startEvent("ruby raid") then
		player:tell(T("This is not the time for a raid."))
	end
end

function eventEnded(name, won)
	if name == "example/ruby raid" and won then
		world.set("raids", (world.get("raids") or 0) + 1) -- Stays with the world
		world.notifyAll(T("Raids won here:") .. " " .. world.get("raids"))
	end
end
