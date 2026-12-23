#include "minicraft/item/ClothingItem.h"

#include "minicraft/core/Game.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"

namespace minicraft {

ArrayList<Item*>* ClothingItem::getAllInstances() {
	ArrayList<Item*>* items = new ArrayList<Item*>();

	items->add(new ClothingItem(
		u"Red Clothes"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"red_clothes"_s), Color::get(1, 204, 0, 0)));
	items->add(new ClothingItem(
		u"Blue Clothes"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"blue_clothes"_s), Color::get(1, 0, 0, 204)));
	items->add(new ClothingItem(
		u"Green Clothes"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"green_clothes"_s), Color::get(1, 0, 204, 0)));
	items->add(new ClothingItem(u"Yellow Clothes"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"yellow_clothes"_s),
		Color::get(1, 204, 204, 0)));
	items->add(new ClothingItem(
		u"Black Clothes"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"black_clothes"_s), Color::get(1, 51)));
	items->add(new ClothingItem(u"Orange Clothes"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"orange_clothes"_s),
		Color::get(1, 255, 102, 0)));
	items->add(new ClothingItem(u"Purple Clothes"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"purple_clothes"_s),
		Color::get(1, 102, 0, 153)));
	items->add(new ClothingItem(
		u"Cyan Clothes"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"cyan_clothes"_s), Color::get(1, 0, 102, 153)));
	items->add(new ClothingItem(u"Reg Clothes"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"reg_clothes"_s),
		Color::get(1, 51, 51, 0))); // Dark Green

	return items;
}

ClothingItem::ClothingItem(String name, SpriteLinker::LinkedSprite* sprite, int pcol) : ClothingItem(name, 1, sprite, pcol) {}

ClothingItem::ClothingItem(String name, int count, SpriteLinker::LinkedSprite* sprite, int pcol) : StackableItem(name, sprite, count) {
	playerCol = pcol;
}

bool ClothingItem::interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) {
	if (player->shirtColor == playerCol) {
		return false;
	} else {
		if (!Game::isMode(u"minicraft.settings.mode.creative"_s)) {
			ClothingItem* lastClothing = cast<ClothingItem>(getAllInstances()
					->stream()
					->filter(lambda<Predicate<Item*>>([=, this](Item* i) -> bool {
						return instanceOf<ClothingItem>(i) && cast<ClothingItem>(i)->playerCol == player->shirtColor;
					}))
					->findAny()
					->orElse(nullptr));
			if (lastClothing == nullptr) {
				lastClothing = cast<ClothingItem>(Items::get(u"Reg Clothes"_s));
			}
			lastClothing = lastClothing->copy();
			lastClothing->count = 1;
			player->tryAddToInvOrDrop(lastClothing);
		}
		player->shirtColor = playerCol;
		return StackableItem::interactOn(true);
	}
}

bool ClothingItem::interactsWithWorld() {
	return false;
}

ClothingItem* ClothingItem::copy() {
	return new ClothingItem(getName(), count, sprite, playerCol);
}

} // namespace minicraft
