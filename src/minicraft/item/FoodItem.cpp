#include "minicraft/item/FoodItem.h"

#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"

namespace minicraft {

ArrayList<Item*>* FoodItem::getAllInstances() {
	ArrayList<Item*>* items = new ArrayList<Item*>();

	items->add(new FoodItem(u"Baked Potato"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"baked_potato"_s), 1));
	items->add(new FoodItem(u"Apple"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"apple"_s), 1));
	items->add(new FoodItem(u"Raw Pork"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"pork"_s), 1));
	items->add(new FoodItem(u"Raw Fish"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"fish"_s), 1));
	items->add(new FoodItem(u"Raw Beef"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"beef"_s), 1));
	items->add(new FoodItem(u"Bread"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"bread"_s), 2));
	items->add(new FoodItem(u"Cooked Fish"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"cooked_fish"_s), 3));
	items->add(new FoodItem(u"Cooked Pork"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"cooked_pork"_s), 3));
	items->add(new FoodItem(u"Steak"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"cooked_beef"_s), 3));
	items->add(new FoodItem(u"Gold Apple"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"golden_apple"_s), 10));

	return items;
}

FoodItem::FoodItem(String name, SpriteLinker::LinkedSprite* sprite, int feed) : FoodItem(name, sprite, 1, feed) {}

FoodItem::FoodItem(String name, SpriteLinker::LinkedSprite* sprite, int count, int feed) : StackableItem(name, sprite, count) {
	this->feed = feed;
}

bool FoodItem::interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) {
	bool success = false;
	if (count > 0 && player->hunger < Player::maxHunger
		&& player->payStamina(staminaCost)) {                                 // If the player has hunger to fill, and stamina to pay...
		player->hunger = Math::min(player->hunger + feed, Player::maxHunger); // Restore the hunger
		success = true;
	}

	return StackableItem::interactOn(success);
}

bool FoodItem::interactsWithWorld() {
	return false;
}

FoodItem* FoodItem::copy() {
	return new FoodItem(getName(), sprite, count, feed);
}

} // namespace minicraft
