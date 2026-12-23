#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Entity;
class Level;
class Screen;
class SpriteAnimation;

class WaterTile : public Tile {
	static SpriteAnimation* sprite;

public:
	explicit WaterTile(String name);
	bool connectsToFluid(Level* level, int x, int y) override;
	void render(Screen* screen, Level* level, int x, int y) override;
	bool mayPass(Level* level, int x, int y, Entity* e) override;
	bool tick(Level* level, int xt, int yt) override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
