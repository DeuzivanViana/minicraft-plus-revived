#include "minicraft/level/tile/WaterTile.h"

#include "minicraft/entity/Entity.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/HoleTile.h"
#include "minicraft/level/tile/LavaTile.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

SpriteAnimation* WaterTile::sprite = nullptr;

void WaterTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	sprite = (new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"water"_s))
				 ->setConnectionChecker(lambda<SpriteAnimation::TileConnectionChecker>(
					 [=](Level* level, int x, int y, Tile* tile, bool side) -> bool { return tile->connectsToFluid(level, x, y); }))
				 ->setSingletonWithConnective(true);
}

WaterTile::WaterTile(String name) : Tile(name, sprite) {}

bool WaterTile::connectsToFluid(Level* level, int x, int y) {
	return true;
}

void WaterTile::render(Screen* screen, Level* level, int x, int y) {
	// Render logic for lava stone biome
	if (level->getTile(x + 1, y) == Tiles::get(u"Ashed Dirt"_s) || level->getTile(x - 1, y) == Tiles::get(u"Ashed Dirt"_s)
		|| level->getTile(x, y + 1) == Tiles::get(u"Ashed Dirt"_s) || level->getTile(x, y - 1) == Tiles::get(u"Ashed Dirt"_s)
		|| level->getTile(x + 1, y) == Tiles::get(u"Hard rock"_s) || level->getTile(x - 1, y) == Tiles::get(u"Hard rock"_s)
		|| level->getTile(x, y + 1) == Tiles::get(u"Hard rock"_s) || level->getTile(x, y - 1) == Tiles::get(u"Hard rock"_s)) {
		Tiles::get(u"Ashed Dirt"_s)->render(screen, level, x, y);
	} else {
		Tiles::get(u"dirt"_s)->render(screen, level, x, y);
	}
	sprite->render(screen, level, x, y);
}

bool WaterTile::mayPass(Level* level, int x, int y, Entity* e) {
	return e->canSwim();
}

bool WaterTile::tick(Level* level, int xt, int yt) {
	int xn = xt;
	int yn = yt;

	if (random->nextBoolean()) {
		xn += random->nextInt(2) * 2 - 1;
	} else {
		yn += random->nextInt(2) * 2 - 1;
	}

	if (instanceOf<HoleTile>(level->getTile(xn, yn))) {
		level->setTile(xn, yn, this);
	}

	// These set only the non-diagonally adjacent lava tiles to obsidian
	for (int x = -1; x < 2; x++) {
		if (instanceOf<LavaTile>(level->getTile(xt + x, yt))) {
			level->setTile(xt + x, yt, Tiles::get(u"Raw Obsidian"_s));
		}
	}
	for (int y = -1; y < 2; y++) {
		if (instanceOf<LavaTile>(level->getTile(xt, yt + y))) {
			level->setTile(xt, yt + y, Tiles::get(u"Raw Obsidian"_s));
		}
	}
	return false;
}

} // namespace minicraft
