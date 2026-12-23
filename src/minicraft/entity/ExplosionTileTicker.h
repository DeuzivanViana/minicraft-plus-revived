#pragma once

#include "minicraft/entity/Entity.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Level;
class Screen;
class Tile;

// This is a kind of tile entity. Maybe this should be savable.
class ExplosionTileTicker : public Entity {
	static constexpr int EXPLOSION_TIME = 18; // 18 ticks == 0.3 second
	Level* level = nullptr;
	int x = 0;
	int y = 0;
	int r = 0;
	int tick_ = 0;

public:
	ExplosionTileTicker(Level* level, int x, int y, int r);
	static void addTicker(Level* level, int x, int y, int r);

private:
	static bool explodeBlacklistCheck(Tile* tile, int x, int y);
	static bool explodedTileCheck(Tile* tile, int x, int y);

public:
	void render(Screen* screen) override;
	void tick() override;
};

} // namespace minicraft
