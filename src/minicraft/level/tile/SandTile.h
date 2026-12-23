#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Entity;
class Item;
class Level;
class Player;
class Screen;
class SpriteAnimation;

class SandTile : public Tile {
	static SpriteAnimation* sprite;

public:
	explicit SandTile(String name);
	bool connectsToSand(Level* level, int x, int y) override;
	void render(Screen* screen, Level* level, int x, int y) override;
	bool tick(Level* level, int x, int y) override;
	void steppedOn(Level* level, int x, int y, Entity* entity) override;
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
