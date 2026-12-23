#include "minicraft/entity/mob/Skeleton.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/Arrow.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/Level.h"

namespace minicraft {

Array<Array<Array<SpriteLinker::LinkedSprite*>>> Skeleton::sprites;

void Skeleton::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();

	sprites = Array<Array<Array<SpriteLinker::LinkedSprite*>>> {Mob::compileMobSpriteAnimations(0, 0, u"skeleton"_s),
		Mob::compileMobSpriteAnimations(0, 2, u"skeleton"_s), Mob::compileMobSpriteAnimations(0, 4, u"skeleton"_s),
		Mob::compileMobSpriteAnimations(0, 6, u"skeleton"_s)};
}

Skeleton::Skeleton(int lvl) : EnemyMob(lvl, sprites, 6, true, 100, 45, 200) {
	arrowtime = divide(500, lvl + 5);
	artime = arrowtime;
}

void Skeleton::tick() {
	EnemyMob::tick();

	if (skipTick()) {
		return;
	}

	Player* player = getClosestPlayer();
	if (player != nullptr && randomWalkTime == 0
		&& !Game::isMode(
			u"minicraft.settings.mode.creative"_s)) { // Run if there is a player nearby, the skeleton has finished their random walk, and gamemode is not creative.
		artime--;

		int xd = player->x - x;
		int yd = player->y - y;
		if (xd * xd + yd * yd < 100 * 100) {
			if (artime < 1) {
				level->add(new Arrow(this, dir, lvl));
				artime = arrowtime;
			}
		}
	}
}

void Skeleton::die() {
	Array<int> diffrands = Array<int> {20, 20, 30};
	Array<int> diffvals = Array<int> {13, 18, 28};
	int diff = Settings::getIdx(u"diff"_s);

	int count = random->nextInt(3 - diff) + 1;
	int bookcount = random->nextInt(1) + 1;
	int rand = random->nextInt(diffrands[diff]);

	if (rand <= diffvals[diff]) {
		level->dropItem(x, y, count, Array<Item*> {Items::get(u"bone"_s), Items::get(u"arrow"_s)});
	} else if (diff == 0 && rand >= 19) {
		// Rare chance of 10 arrows on easy mode
		level->dropItem(x, y, 10, Array<Item*> {Items::get(u"arrow"_s)});
	} else {
		level->dropItem(x, y, bookcount, Array<Item*> {Items::get(u"Antidious"_s), Items::get(u"arrow"_s)});
	}

	EnemyMob::die();
}

} // namespace minicraft
