#pragma once

#include "minicraft/level/tile/DoorTile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Item;
class Level;
class Mob;
class Player;

class BossDoorTile : public DoorTile {
	static constexpr String doorMsg = u"minicraft.notification.defeat_obsidian_knight_first"_s;

public:
	BossDoorTile();
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;
	bool hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) override;
	using Tile::hurt;
};

} // namespace minicraft
