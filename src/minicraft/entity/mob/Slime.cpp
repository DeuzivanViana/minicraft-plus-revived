#include "minicraft/entity/mob/Slime.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"

namespace minicraft {

Array<Array<Array<SpriteLinker::LinkedSprite*>>> Slime::sprites;

void Slime::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();

	sprites = Array<Array<Array<SpriteLinker::LinkedSprite*>>> {
		Array<Array<SpriteLinker::LinkedSprite*>> {Mob::compileSpriteList(0, 0, 2, 2, 0, 2, u"slime"_s)},
		Array<Array<SpriteLinker::LinkedSprite*>> {Mob::compileSpriteList(0, 2, 2, 2, 0, 2, u"slime"_s)},
		Array<Array<SpriteLinker::LinkedSprite*>> {Mob::compileSpriteList(0, 4, 2, 2, 0, 2, u"slime"_s)},
		Array<Array<SpriteLinker::LinkedSprite*>> {Mob::compileSpriteList(0, 6, 2, 2, 0, 2, u"slime"_s)}};
}

Slime::Slime(int lvl) : EnemyMob(lvl, sprites, 1, true, 50, 60, 40) {}

void Slime::tick() {
	EnemyMob::tick();

	/// jumpTime from 0 to -10 (or less) is the slime deciding where to jump.
	/// 10 to 0 is it jumping.

	if (jumpTime <= -10 && (xmov != 0 || ymov != 0)) {
		jumpTime = 10;
	}

	jumpTime--;
	if (jumpTime == 0) {
		xmov = ymov = 0;
	}
}

void Slime::randomizeWalkDir(bool byChance) {
	if (jumpTime > 0) {
		return;
	} // Direction cannot be changed if slime is already jumping.
	EnemyMob::randomizeWalkDir(byChance);
}

bool Slime::move(int xd, int yd) {
	bool result = EnemyMob::move(xd, yd);
	dir = Direction::DOWN;
	return result;
}

void Slime::render(Screen* screen) {
	int oldy = y;
	if (jumpTime > 0) {
		walkDist = 8; // Set to jumping sprite.
		y -= 4;       // Raise up a bit.
	} else {
		walkDist = 0;
	} // Set to ground sprite.

	dir = Direction::DOWN;

	EnemyMob::render(screen);

	y = oldy;
}

void Slime::die() {
	dropItem(
		1, Game::isMode(u"minicraft.settings.mode.score"_s) ? 2 : 4 - Settings::getIdx(u"diff"_s), Array<Item*> {Items::get(u"slime"_s)});

	EnemyMob::die(); // Parent death call
}

} // namespace minicraft
