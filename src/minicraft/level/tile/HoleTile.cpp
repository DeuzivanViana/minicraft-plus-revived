#include "minicraft/level/tile/HoleTile.h"

#include "minicraft/entity/Entity.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

SpriteAnimation* HoleTile::sprite = nullptr;

void HoleTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	sprite = (new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"hole"_s))
				 ->setConnectionChecker(lambda<SpriteAnimation::TileConnectionChecker>(
					 [=](Level* level, int x, int y, Tile* tile, bool side) -> bool { return tile->connectsToFluid(level, x, y); }))
				 ->setSingletonWithConnective(true);
}

HoleTile::HoleTile(String name) : Tile(name, sprite) {}

bool HoleTile::connectsToSand(Level* level, int x, int y) {
	return true;
}

bool HoleTile::connectsToFluid(Level* level, int x, int y) {
	return true;
}

void HoleTile::render(Screen* screen, Level* level, int x, int y) {
	Tiles::get(u"dirt"_s)->render(screen, level, x, y);
	sprite->render(screen, level, x, y);
}

bool HoleTile::mayPass(Level* level, int x, int y, Entity* e) {
	return e->canSwim();
}

} // namespace minicraft
