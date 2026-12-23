#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Entity;
class Level;
class Screen;

class InfiniteFallTile : public Tile {
public:
	explicit InfiniteFallTile(String name);
	void render(Screen* screen, Level* level, int x, int y) override;
	bool tick(Level* level, int xt, int yt) override;
	bool mayPass(Level* level, int x, int y, Entity* e) override;
};

} // namespace minicraft
