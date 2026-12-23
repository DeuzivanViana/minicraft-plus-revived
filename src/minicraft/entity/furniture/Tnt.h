#pragma once

#include "minicraft/entity/furniture/Furniture.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Item;
class Player;
class Screen;

class Tnt : public Furniture {
	static int FUSE_TIME;
	static int BLAST_RADIUS;
	static int BLAST_DAMAGE;
	int ftik = 0;
	bool fuseLit = false;

public:
	/**
	 * Creates a new tnt furniture.
	 */
	Tnt();
	void tick() override;
	void render(Screen* screen) override;
	bool interact(Player* player, Item* heldItem, Direction* attackDir) override;
};

} // namespace minicraft
