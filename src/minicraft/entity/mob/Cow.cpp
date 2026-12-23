#include "minicraft/entity/mob/Cow.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/GrassTile.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

Array<Array<SpriteLinker::LinkedSprite*>> Cow::sprites;

void Cow::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();

	sprites = Mob::compileMobSpriteAnimations(0, 0, u"cow"_s);
}

Cow::Cow() : PassiveMob(sprites, 5) {}

void Cow::die() {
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
		max = 1;
	}

	dropItem(min, max, Array<Item*> {Items::get(u"leather"_s), Items::get(u"raw beef"_s)});

	PassiveMob::die();
}

void Cow::tick() {
	PassiveMob::tick();
	Tile* tile = level->getTile(x >> 4, y >> 4);
	if (instanceOf<GrassTile>(tile) && random->nextInt(1000) == 0) { // Grazing without any benefits.
		level->setTile(x >> 4, y >> 4, Tiles::get(u"dirt"_s));
	}
}

} // namespace minicraft
