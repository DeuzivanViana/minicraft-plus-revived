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

class DirtTile : public Tile {
	static Array<SpriteAnimation*> levelSprite;

public:
	explicit DirtTile(String name);

protected:
	static int dCol(int depth);
	static int dIdx(int depth);

public:
	void render(Screen* screen, Level* level, int x, int y) override;
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
