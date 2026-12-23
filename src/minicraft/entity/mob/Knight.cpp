#include "minicraft/entity/mob/Knight.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"

namespace minicraft {

Array<Array<Array<SpriteLinker::LinkedSprite*>>> Knight::sprites;

void Knight::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();

	sprites = Array<Array<Array<SpriteLinker::LinkedSprite*>>> {Mob::compileMobSpriteAnimations(0, 0, u"knight"_s),
		Mob::compileMobSpriteAnimations(0, 2, u"knight"_s), Mob::compileMobSpriteAnimations(0, 4, u"knight"_s),
		Mob::compileMobSpriteAnimations(0, 6, u"knight"_s)};
}

Knight::Knight(int lvl) : EnemyMob(lvl, sprites, 9, 100) {}

void Knight::die() {
	if (Settings::get(u"diff"_s)->equals(box(u"minicraft.settings.difficulty.easy"_s))) {
		dropItem(1, 3, Array<Item*> {Items::get(u"shard"_s)});
	} else {
		dropItem(0, 2, Array<Item*> {Items::get(u"shard"_s)});
	}

	if (random->nextInt(divide(divide(24, lvl), Settings::getIdx(u"diff"_s) + 1)) == 0) {
		dropItem(1, 1, Array<Item*> {Items::get(u"key"_s)});
	}

	EnemyMob::die();
}

} // namespace minicraft
