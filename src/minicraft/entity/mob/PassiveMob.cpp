#include "minicraft/entity/mob/PassiveMob.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/mob/MobAi.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

PassiveMob::PassiveMob(Array<Array<SpriteLinker::LinkedSprite*>> sprites) : PassiveMob(sprites, 3) {}

PassiveMob::PassiveMob(Array<Array<SpriteLinker::LinkedSprite*>> sprites, int healthFactor)
	: MobAi(sprites, 5 + healthFactor * Settings::getIdx(u"diff"_s), 5 * 60 * Updater::normSpeed, 45, 40) {}

void PassiveMob::handleDespawn() {
	if (isWithinLight()) {
		return;
	} // Do not despawn when it is within light.
	MobAi::handleDespawn();
}

void PassiveMob::render(Screen* screen) {
	MobAi::render(screen);
}

void PassiveMob::randomizeWalkDir(bool byChance) {
	if ((xmov == 0 && ymov == 0 && random->nextInt(5) == 0) || byChance || random->nextInt(randomWalkChance) == 0) {
		randomWalkTime = randomWalkDuration;

		// Multiple at end ups the chance of not moving by 50%.
		xmov = (random->nextInt(3) - 1) * random->nextInt(2);
		ymov = (random->nextInt(3) - 1) * random->nextInt(2);
	}
}

void PassiveMob::die() {
	MobAi::die(15);
}

bool PassiveMob::checkStartPos(Level* level, int x, int y) {
	int r = (Game::isMode(u"minicraft.settings.mode.score"_s) ? 22 : 15)
			+ (Updater::getTime() == Updater::Time::Night ? 0 : 5); // Get no-mob radius by

	if (!MobAi::checkStartPos(level, x, y, 80, r)) {
		return false;
	}

	Tile* tile = level->getTile(x >> 4, y >> 4);
	return tile == Tiles::get(u"grass"_s) || tile == Tiles::get(u"flower"_s);
}

int PassiveMob::getMaxLevel() {
	return 1;
}

} // namespace minicraft
