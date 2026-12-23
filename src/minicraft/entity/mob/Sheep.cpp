#include "minicraft/entity/mob/Sheep.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/DyeItem.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/item/ToolType.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/GrassTile.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

HashMap<DyeItem::DyeColor*, Array<Array<SpriteLinker::LinkedSprite*>>>* Sheep::sprites = nullptr;
HashMap<DyeItem::DyeColor*, Array<Array<SpriteLinker::LinkedSprite*>>>* Sheep::cutSprites = nullptr;

void Sheep::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	DyeItem::DyeColor::initClass();
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();

	sprites = new HashMap<DyeItem::DyeColor*, Array<Array<SpriteLinker::LinkedSprite*>>>();
	cutSprites = new HashMap<DyeItem::DyeColor*, Array<Array<SpriteLinker::LinkedSprite*>>>();

	for (DyeItem::DyeColor* color : DyeItem::DyeColor::values()) {
		Array<Array<SpriteLinker::LinkedSprite*>> mobSprites = Mob::compileMobSpriteAnimations(0, 0, u"sheep"_s);
		for (Array<SpriteLinker::LinkedSprite*> mobSprite : mobSprites) {
			for (SpriteLinker::LinkedSprite* linkedSprite : mobSprite) {
				linkedSprite->setColor(color->color);
			}
		}
		sprites->put(color, mobSprites);
		mobSprites = Mob::compileMobSpriteAnimations(0, 2, u"sheep"_s);
		for (Array<SpriteLinker::LinkedSprite*> mobSprite : mobSprites) {
			for (SpriteLinker::LinkedSprite* linkedSprite : mobSprite) {
				linkedSprite->setColor(color->color);
			}
		}
		cutSprites->put(color, mobSprites);
	}
}

Sheep::Sheep() : Sheep(DyeItem::DyeColor::WHITE) {}

Sheep::Sheep(DyeItem::DyeColor* color) : PassiveMob((Array<Array<SpriteLinker::LinkedSprite*>>)nullptr) {
	this->color = color;
}

void Sheep::render(Screen* screen) {
	int xo = x - 8;
	int yo = y - 11;

	Array<Array<SpriteLinker::LinkedSprite*>> curAnim = cut ? cutSprites->get(color) : sprites->get(color);

	SpriteLinker::LinkedSprite* curSprite = curAnim[dir->getDir()][modulo(walkDist >> 3, curAnim[dir->getDir()].length)];
	if (hurtTime > 0) {
		screen->render(xo, yo, curSprite->getSprite(), true);
	} else {
		screen->render(xo, yo, curSprite);
	}
}

void Sheep::tick() {
	PassiveMob::tick();
	Tile* tile = level->getTile(x >> 4, y >> 4);
	if (instanceOf<GrassTile>(tile) && random->nextInt(1000) == 0) { // Grazing
		level->setTile(x >> 4, y >> 4, Tiles::get(u"dirt"_s));
		cut = false;
	}
}

bool Sheep::interact(Player* player, Item* item, Direction* attackDir) {
	if (instanceOf<ToolItem>(item)) {
		if (!cut && cast<ToolItem>(item)->type == ToolType::Shears) {
			cut = true;
			dropItem(1, 3, Array<Item*> {Items::get(color->toString().replace(u'_', u' ') + u" Wool"_s)});
			cast<ToolItem>(item)->payDurability();
			return true;
		}
	} else if (instanceOf<DyeItem>(item)) {
		color = cast<DyeItem>(item)->color;
		cast<DyeItem>(item)->count--;
		return true;
	}
	return false;
}

void Sheep::die() {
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

	if (!cut) {
		dropItem(min, max, Array<Item*> {Items::get(color->toString().replace(u'_', u' ') + u" Wool"_s)});
	}
	dropItem(min, max, Array<Item*> {Items::get(u"Raw Beef"_s)});

	PassiveMob::die();
}

} // namespace minicraft
