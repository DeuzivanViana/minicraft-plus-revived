#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Entity;
class Item;
class Level;
class Player;

class LavaBrickTile : public Tile {
public:
	explicit LavaBrickTile(String name);
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;
	void bumpedInto(Level* level, int x, int y, Entity* entity) override;
	bool mayPass(Level* level, int x, int y, Entity* e) override;
};

} // namespace minicraft
