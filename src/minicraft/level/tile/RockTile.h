#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Entity;
class Item;
class Level;
class Mob;
class Player;
class Screen;
class SpriteAnimation;

// This is the normal stone you see underground and on the surface, that drops coal and stone.
class RockTile : public Tile {
	static SpriteAnimation* sprite;
	bool dropCoal = false;
	int maxHealth = 50;
	int damage = 0;

public:
	explicit RockTile(String name);
	void render(Screen* screen, Level* level, int x, int y) override;
	bool mayPass(Level* level, int x, int y, Entity* e) override;
	bool hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) override;
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;
	void hurt(Level* level, int x, int y, int dmg) override;
	bool tick(Level* level, int xt, int yt) override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
