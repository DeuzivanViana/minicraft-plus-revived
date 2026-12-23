#include "minicraft/entity/mob/Zombie.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/Level.h"

namespace minicraft {

Array<Array<Array<SpriteLinker::LinkedSprite*>>> Zombie::sprites;

void Zombie::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();

	sprites = Array<Array<Array<SpriteLinker::LinkedSprite*>>> {Mob::compileMobSpriteAnimations(0, 0, u"zombie"_s),
		Mob::compileMobSpriteAnimations(0, 2, u"zombie"_s), Mob::compileMobSpriteAnimations(0, 4, u"zombie"_s),
		Mob::compileMobSpriteAnimations(0, 6, u"zombie"_s)};
}

Zombie::Zombie(int lvl) : EnemyMob(lvl, sprites, 5, 100) {}

void Zombie::die() {
	if (Settings::get(u"diff"_s)->equals(box(u"minicraft.settings.difficulty.easy"_s))) {
		dropItem(2, 4, Array<Item*> {Items::get(u"cloth"_s)});
	}
	if (Settings::get(u"diff"_s)->equals(box(u"minicraft.settings.difficulty.normal"_s))) {
		dropItem(1, 3, Array<Item*> {Items::get(u"cloth"_s)});
	}
	if (Settings::get(u"diff"_s)->equals(box(u"minicraft.settings.difficulty.hard"_s))) {
		dropItem(1, 2, Array<Item*> {Items::get(u"cloth"_s)});
	}

	if (random->nextInt(60) == 2) {
		level->dropItem(x, y, Items::get(u"iron"_s));
	}

	if (random->nextInt(40) == 19) {
		int rand = random->nextInt(3);
		if (rand == 0) {
			level->dropItem(x, y, Items::get(u"green clothes"_s));
		} else if (rand == 1) {
			level->dropItem(x, y, Items::get(u"red clothes"_s));
		} else if (rand == 2) {
			level->dropItem(x, y, Items::get(u"blue clothes"_s));
		}
	}

	if (random->nextInt(100) < 4) {
		level->dropItem(x, y, Items::get(u"Potato"_s));
	}

	EnemyMob::die();
}

} // namespace minicraft
