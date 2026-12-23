#include "minicraft/entity/mob/Snake.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"

namespace minicraft {

Array<Array<Array<SpriteLinker::LinkedSprite*>>> Snake::sprites;

void Snake::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();

	sprites = Array<Array<Array<SpriteLinker::LinkedSprite*>>> {Mob::compileMobSpriteAnimations(0, 0, u"snake"_s),
		Mob::compileMobSpriteAnimations(0, 2, u"snake"_s), Mob::compileMobSpriteAnimations(0, 4, u"snake"_s),
		Mob::compileMobSpriteAnimations(0, 6, u"snake"_s)};
}

Snake::Snake(int lvl) : EnemyMob(lvl, sprites, lvl > 1 ? 8 : 7, 100) {}

void Snake::touchedBy(Entity* entity) {
	if (instanceOf<Player>(entity)) {
		int damage = lvl + Settings::getIdx(u"diff"_s);
		cast<Player>(entity)->hurt(this, damage);
	}
}

void Snake::die() {
	int num = Settings::get(u"diff"_s)->equals(box(u"minicraft.settings.difficulty.hard"_s)) ? 1 : 0;
	dropItem(num, num + 1, Array<Item*> {Items::get(u"scale"_s)});

	if (random->nextInt(divide(divide(24, lvl), Settings::getIdx(u"diff"_s) + 1)) == 0) {
		dropItem(1, 1, Array<Item*> {Items::get(u"key"_s)});
	}

	EnemyMob::die();
}

} // namespace minicraft
