#pragma once

#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/tile/farming/FarmTile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Entity;
class Item;
class Level;
class Mob;
class Player;

class CropTile : public FarmTile {
protected:
	String seed;
	int maxAge = 7; // Must be a bit mask.

public:
	CropTile(String name, String seed);
	bool hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) override;
	bool tick(Level* level, int xt, int yt) override;

private:
	static SpriteLinker::LinkedSprite* particleSprite;

public:
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;

protected:
	/**
	 * Default harvest method, used for everything that doesn't really need any special behavior.
	 */
	void harvest(Level* level, int x, int y, Entity* entity);

public:
	int getFertilization(int data);

	/**
	 * Fertilization: Each magnitude of fertilization (by 1) increases the chance of growth by 1/30.
	 * (The addition by fertilization is rounded down to the nearest integer in chance calculation)
	 * For example, if the chance is originally 10% (1/10), the final chance with 30 fertilization will be 20% (2/10).
	 */
	void fertilize(Level* level, int x, int y, int amount);
	using Tile::hurt;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
