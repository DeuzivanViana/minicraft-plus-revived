#pragma once

#include "minicraft/level/tile/FloorTile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Item;
class Level;
class Player;

class BossFloorTile : public FloorTile {
	static constexpr String floorMsg = u"minicraft.notification.defeat_obsidian_knight_first"_s;

public:
	BossFloorTile();
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;
};

} // namespace minicraft
