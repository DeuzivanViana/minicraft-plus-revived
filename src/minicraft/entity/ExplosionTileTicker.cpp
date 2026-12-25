#include "minicraft/entity/ExplosionTileTicker.h"

#include "minicraft/entity/Entity.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/ExplodedTile.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/MissingTile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/mod/ModRules.h"

namespace minicraft {

ExplosionTileTicker::ExplosionTileTicker(Level* level, int x, int y, int r) : Entity(0, 0) {
	this->level = level;
	this->x = x;
	this->y = y;
	this->r = r;
	level->setAreaTiles(x, y, r, Tiles::get(u"explode"_s), 0, lambda<Level::TileCheck>([=, this](Tile* arg, int arg2, int arg3) -> bool {
		return ExplosionTileTicker::explodeBlacklistCheck(arg, arg2, arg3);
	}));
}

void ExplosionTileTicker::addTicker(Level* level, int x, int y, int r) {
	if (!ModRules::get().explosionsBreakTiles) {
		return;
	}
	level->add(new ExplosionTileTicker(level, x, y, r), x * 16 + 8, y * 16 + 8);
}

bool ExplosionTileTicker::explodeBlacklistCheck(Tile* tile, int x, int y) {
	return !Tiles::explosionBlacklist->contains(Short(tile->id)) && !instanceOf<MissingTile>(tile);
}

bool ExplosionTileTicker::explodedTileCheck(Tile* tile, int x, int y) {
	return instanceOf<ExplodedTile>(tile);
}

void ExplosionTileTicker::render(Screen* screen) {}

void ExplosionTileTicker::tick() {
	if (tick_ == EXPLOSION_TIME) { // Does the explosion
		if (level->depth != 1) {
			level->setAreaTiles(x, y, r, Tiles::get(u"hole"_s), 0,
				lambda<Level::TileCheck>(
					[=, this](Tile* arg, int arg2, int arg3) -> bool { return ExplosionTileTicker::explodedTileCheck(arg, arg2, arg3); }));
		} else {
			level->setAreaTiles(x, y, r, Tiles::get(u"Infinite Fall"_s), 0,
				lambda<Level::TileCheck>(
					[=, this](Tile* arg, int arg2, int arg3) -> bool { return ExplosionTileTicker::explodedTileCheck(arg, arg2, arg3); }));
		}

		remove();
	}

	tick_++;
}

} // namespace minicraft
