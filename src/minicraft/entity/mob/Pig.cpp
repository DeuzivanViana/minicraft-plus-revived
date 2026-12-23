#include "minicraft/entity/mob/Pig.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"

namespace minicraft {

Array<Array<SpriteLinker::LinkedSprite*>> Pig::sprites;

void Pig::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();

	sprites = Mob::compileMobSpriteAnimations(0, 0, u"pig"_s);
}

Pig::Pig() : PassiveMob(sprites) {}

void Pig::die() {
	int min = 0;
	int max = 0;
	if (Settings::get(u"diff"_s)->equals(box(u"minicraft.settings.difficulty.easy"_s))) {
		min = 1;
		max = 3;
	}
	if (Settings::get(u"diff"_s)->equals(box(u"minicraft.settings.difficulty.normal"_s))) {
		min = 1;
		max = 2;
	}
	if (Settings::get(u"diff"_s)->equals(box(u"minicraft.settings.difficulty.hard"_s))) {
		min = 0;
		max = 2;
	}

	dropItem(min, max, Array<Item*> {Items::get(u"raw pork"_s)});

	PassiveMob::die();
}

} // namespace minicraft
