#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Item;
class Level;
class Player;

class AshedDirtTile : public Tile {
public:
	AshedDirtTile();
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;
};

} // namespace minicraft
