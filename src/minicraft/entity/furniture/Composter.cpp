#include "minicraft/entity/furniture/Composter.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/furniture/Furniture.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/level/Level.h"

namespace minicraft {

SpriteLinker::LinkedSprite* Composter::sprite = nullptr;
SpriteLinker::LinkedSprite* Composter::spriteFilled = nullptr;
SpriteLinker::LinkedSprite* Composter::spriteFull = nullptr;
SpriteLinker::LinkedSprite* Composter::itemSprite = nullptr;

void Composter::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();

	sprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"composter"_s);
	spriteFilled = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"composter_filled"_s);
	spriteFull = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"composter_full"_s);
	itemSprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"composter"_s);
}

Composter::Composter() : Furniture(u"Composter"_s, sprite, itemSprite) {}

bool Composter::interact(Player* player, Item* item, Direction* attackDir) {
	if (compost == MAX_COMPOST) {
		compost = 0;
		StackableItem* i = cast<StackableItem>(Items::get(u"Fertilizer"_s)->copy());
		i->count = 1;
		player->getLevel()->dropItem(x, y, i);
		refreshStatus();
		return true;
	}

	if (instanceOf<StackableItem>(item)) {
		// 100% compost as they are heavy food
		if (item->getName().equalsIgnoreCase(u"Baked Potato"_s) || item->getName().equalsIgnoreCase(u"Bread"_s)) {
			compost++;
			cast<StackableItem>(item)->count--;
			refreshStatus();
			return true;

			// 75% compost as they are crop food
		} else if (item->getName().equalsIgnoreCase(u"Wheat"_s) || item->getName().equalsIgnoreCase(u"Rose"_s)
				   || item->getName().equalsIgnoreCase(u"Flower"_s) || item->getName().equalsIgnoreCase(u"Apple"_s)
				   || item->getName().equalsIgnoreCase(u"Potato"_s) || item->getName().equalsIgnoreCase(u"Carrot"_s)) {
			if (random->nextInt(4) != 0) { // 75%
				compost++;
				cast<StackableItem>(item)->count--;
				refreshStatus();
				return true;
			}

			// 66.7& compost as they are seeds
		} else if (item->getName().equalsIgnoreCase(u"Acorn"_s) || item->getName().equalsIgnoreCase(u"Cactus"_s)
				   || item->getName().equalsIgnoreCase(u"Wheat Seeds"_s) || item->getName().equalsIgnoreCase(u"Grass Seeds"_s)) {
			if (random->nextInt(3) != 0) { // 66.7%
				compost++;
				cast<StackableItem>(item)->count--;
				refreshStatus();
				return true;
			}
		}
	}

	return false;
}

void Composter::refreshStatus() {
	if (compost == 0) {
		Furniture::sprite = sprite;
	} else if (compost < MAX_COMPOST) {
		Furniture::sprite = spriteFilled;
	} else {
		Furniture::sprite = spriteFull;
	}
}

} // namespace minicraft
