#include "minicraft/level/tile/LavaTile.h"

#include "minicraft/entity/Entity.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

SpriteAnimation* LavaTile::sprite = nullptr;

void LavaTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	sprite = (new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"lava"_s))
				 ->setConnectionChecker(lambda<SpriteAnimation::TileConnectionChecker>(
					 [=](Level* level, int x, int y, Tile* tile, bool side) -> bool { return tile->connectsToFluid(level, x, y); }))
				 ->setSingletonWithConnective(true);
}

LavaTile::LavaTile(String name) : Tile(name, sprite) {}

bool LavaTile::connectsToSand(Level* level, int x, int y) {
	return true;
}

bool LavaTile::connectsToFluid(Level* level, int x, int y) {
	return true;
}

bool LavaTile::mayPass(Level* level, int x, int y, Entity* e) {
	return e->canSwim();
}

void LavaTile::render(Screen* screen, Level* level, int x, int y) {
	// Render logic for lava stone biome
	if (level->getTile(x + 1, y) == Tiles::get(u"Ashed Dirt"_s) || level->getTile(x - 1, y) == Tiles::get(u"Ashed Dirt"_s)
		|| level->getTile(x, y + 1) == Tiles::get(u"Ashed Dirt"_s) || level->getTile(x, y - 1) == Tiles::get(u"Ashed Dirt"_s)
		|| level->getTile(x + 1, y) == Tiles::get(u"Hard rock"_s) || level->getTile(x - 1, y) == Tiles::get(u"Hard rock"_s)
		|| level->getTile(x, y + 1) == Tiles::get(u"Hard rock"_s) || level->getTile(x, y - 1) == Tiles::get(u"Hard rock"_s)) {
		Tiles::get(u"Ashed Dirt"_s)->render(screen, level, x, y);
	} else {
		Tiles::get(u"dirt"_s)->render(screen, level, x, y);
	}
	Tile::render(screen, level, x, y);
}

bool LavaTile::tick(Level* level, int xt, int yt) {
	int xn = xt;
	int yn = yt;

	if (random->nextBoolean()) {
		xn += random->nextInt(2) * 2 - 1;
	} else {
		yn += random->nextInt(2) * 2 - 1;
	}

	if (level->getTile(xn, yn) == Tiles::get(u"hole"_s)) {
		level->setTile(xn, yn, this);
	}
	return false;
}

int LavaTile::getLightRadius(Level* level, int x, int y) {
	return 6;
}

} // namespace minicraft
