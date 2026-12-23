#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Entity;
class Level;
class Mob;
class Screen;
class SpriteAnimation;

class CactusTile : public Tile {
	static SpriteAnimation* sprite;

public:
	explicit CactusTile(String name);
	bool connectsToSand(Level* level, int x, int y) override;
	bool mayPass(Level* level, int x, int y, Entity* e) override;
	bool hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) override;
	void render(Screen* screen, Level* level, int x, int y) override;
	void bumpedInto(Level* level, int x, int y, Entity* entity) override;
	bool tick(Level* level, int xt, int yt) override;
	using Tile::hurt;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
