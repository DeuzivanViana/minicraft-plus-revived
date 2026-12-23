#pragma once

#include "minicraft/item/DyeItem.h"
#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Entity;
class Item;
class Level;
class Player;
class SpriteAnimation;

class WoolTile : public Tile {
	static HashMap<DyeItem::DyeColor*, SpriteAnimation*>* sprites;

public:
	explicit WoolTile(DyeItem::DyeColor* color);
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;
	bool mayPass(Level* level, int x, int y, Entity* e) override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
