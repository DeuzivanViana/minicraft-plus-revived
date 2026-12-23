#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Entity;
class Item;
class Level;
class Player;
class SpriteAnimation;

class CloudTile : public Tile {
	static SpriteAnimation* sprite;

public:
	explicit CloudTile(String name);
	bool mayPass(Level* level, int x, int y, Entity* e) override;
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
