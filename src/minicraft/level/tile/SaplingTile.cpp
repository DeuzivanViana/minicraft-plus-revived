#include "minicraft/level/tile/SaplingTile.h"

#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"

namespace minicraft {

SpriteAnimation* SaplingTile::sprite = nullptr;

void SaplingTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	sprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"sapling"_s);
}

SaplingTile::SaplingTile(String name, Tile* onType, Tile* growsTo) : Tile(name, sprite) {
	this->onType = onType;
	this->growsTo = growsTo;
	maySpawn_ = true;
}

bool SaplingTile::connectsToGrass(Level* level, int x, int y) {
	return onType->connectsToGrass(level, x, y);
}

bool SaplingTile::connectsToFluid(Level* level, int x, int y) {
	return onType->connectsToFluid(level, x, y);
}

bool SaplingTile::connectsToSand(Level* level, int x, int y) {
	return onType->connectsToSand(level, x, y);
}

void SaplingTile::render(Screen* screen, Level* level, int x, int y) {
	onType->render(screen, level, x, y);
	sprite->render(screen, level, x, y);
}

bool SaplingTile::tick(Level* level, int x, int y) {
	int age = level->getData(x, y) + 1;
	if (age > 110) {
		// Don't grow if there is an entity on this tile.
		if (!level->isEntityOnTile(x, y)) {
			level->setTile(x, y, growsTo);
		}
	} else {
		level->setData(x, y, age);
	}
	return true;
}

bool SaplingTile::hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) {
	level->setTile(x, y, onType);
	Sound::play(u"monsterhurt"_s);
	return true;
}

} // namespace minicraft
