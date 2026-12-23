#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Entity;
class Level;
class SpriteAnimation;

class LavaStoneWallTile : public Tile {
	static SpriteAnimation* sprite;

public:
	LavaStoneWallTile();
	bool mayPass(Level* level, int x, int y, Entity* e) override;
	void hurt(Level* level, int x, int y, int dmg) override;
	bool tick(Level* level, int xt, int yt) override;
	String getName(int data) override;
	using Tile::hurt;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
