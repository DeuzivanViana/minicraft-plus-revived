#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Entity;
class Level;
class SpriteAnimation;

/// This class is for tiles WHILE THEY ARE EXPLODING
class ExplodedTile : public Tile {
	static SpriteAnimation* sprite;

public:
	explicit ExplodedTile(String name);
	bool connectsToFluid(Level* level, int x, int y) override;
	bool connectsToSand(Level* level, int x, int y) override;
	bool mayPass(Level* level, int x, int y, Entity* e) override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
