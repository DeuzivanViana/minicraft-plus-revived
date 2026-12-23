#include "minicraft/level/tile/ExplodedTile.h"

#include "minicraft/entity/Entity.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"

namespace minicraft {

SpriteAnimation* ExplodedTile::sprite = nullptr;

void ExplodedTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	sprite = (new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"exploded"_s))
				 ->setConnectionChecker(lambda<SpriteAnimation::TileConnectionChecker>(
					 [=](Level* level, int x, int y, Tile* tile, bool side) -> bool { return instanceOf<ExplodedTile>(tile); }));
}

ExplodedTile::ExplodedTile(String name) : Tile(name, sprite) {}

bool ExplodedTile::connectsToFluid(Level* level, int x, int y) {
	return true;
}

bool ExplodedTile::connectsToSand(Level* level, int x, int y) {
	return true;
}

bool ExplodedTile::mayPass(Level* level, int x, int y, Entity* e) {
	return true;
}

} // namespace minicraft
