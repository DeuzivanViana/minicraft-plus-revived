#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Item;
class Level;
class Player;
class Screen;
class SpriteAnimation;

class GrassTile : public Tile {
	static SpriteAnimation* sprite;

public:
	explicit GrassTile(String name);
	bool connectsToGrass(Level* level, int x, int y) override;
	bool tick(Level* level, int xt, int yt) override;
	void render(Screen* screen, Level* level, int x, int y) override;
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
