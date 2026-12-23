#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Entity;
class Item;
class Level;
class Player;

class FloorTile : public Tile {
protected:
	Tile::Material* type = nullptr;

public:
	explicit FloorTile(Tile::Material* type);
	FloorTile(Tile::Material* type, String name);
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;
	bool mayPass(Level* level, int x, int y, Entity* e) override;
};

} // namespace minicraft
