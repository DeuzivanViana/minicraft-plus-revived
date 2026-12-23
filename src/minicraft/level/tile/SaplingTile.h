#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Level;
class Mob;
class Screen;
class SpriteAnimation;

class SaplingTile : public Tile {
	static SpriteAnimation* sprite;
	Tile* onType = nullptr;
	Tile* growsTo = nullptr;

public:
	SaplingTile(String name, Tile* onType, Tile* growsTo);
	bool connectsToGrass(Level* level, int x, int y) override;
	bool connectsToFluid(Level* level, int x, int y) override;
	bool connectsToSand(Level* level, int x, int y) override;
	void render(Screen* screen, Level* level, int x, int y) override;
	bool tick(Level* level, int x, int y) override;
	bool hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) override;
	using Tile::hurt;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
