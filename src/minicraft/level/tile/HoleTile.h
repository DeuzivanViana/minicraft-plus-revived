#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Entity;
class Level;
class Screen;
class SpriteAnimation;

class HoleTile : public Tile {
	static SpriteAnimation* sprite;

public:
	explicit HoleTile(String name);
	bool connectsToSand(Level* level, int x, int y) override;
	bool connectsToFluid(Level* level, int x, int y) override;
	void render(Screen* screen, Level* level, int x, int y) override;
	bool mayPass(Level* level, int x, int y, Entity* e) override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
