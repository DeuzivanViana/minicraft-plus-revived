#include "minicraft/item/FishingRodItem.h"

#include "minicraft/core/Game.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

Array<Array<int>> FishingRodItem::LEVEL_CHANCES;
Array<String> FishingRodItem::LEVEL_NAMES;

void FishingRodItem::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	LEVEL_CHANCES =
		Array<Array<int>> {Array<int> {44, 14, 9, 4}, Array<int> {24, 14, 9, 4}, Array<int> {59, 49, 9, 4}, Array<int> {79, 69, 59, 4}};
	LEVEL_NAMES = Array<String> {u"Wood"_s, u"Iron"_s, u"Gold"_s, u"Gem"_s};
}

ArrayList<Item*>* FishingRodItem::getAllInstances() {
	ArrayList<Item*>* items = new ArrayList<Item*>();

	for (int i = 0; i < 4; i++) {
		items->add(new FishingRodItem(i));
	}

	return items;
}

FishingRodItem::FishingRodItem(int level)
	: Item(LEVEL_NAMES[level] + u" Fishing Rod"_s,
		  new SpriteLinker::LinkedSprite(
			  SpriteLinker::SpriteType::Item, LEVEL_NAMES[level].toLowerCase().replace(u"wood"_s, u"wooden"_s) + u"_fishing_rod"_s)) {
	random = new Random();
	this->level = level;
}

int FishingRodItem::getChance(int idx, int level) {
	return LEVEL_CHANCES[level][idx];
}

bool FishingRodItem::interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) {
	if (tile == Tiles::get(u"water"_s) && !player->isSwimming()) { // Make sure not to use it if swimming
		uses++;
		player->isFishing = true;
		player->fishingLevel = this->level;
		return true;
	}

	return false;
}

bool FishingRodItem::canAttack() {
	return false;
}

bool FishingRodItem::isDepleted() {
	if (random->nextInt(100)
		> 120 - uses + level * 6) { // Breaking is random, the lower the level, and the more times you use it, the higher the chance
		Game::notifications->add(u"Your Fishing rod broke."_s);
		return true;
	}
	return false;
}

Item* FishingRodItem::copy() {
	FishingRodItem* item = new FishingRodItem(this->level);
	item->uses = this->uses;
	return item;
}

} // namespace minicraft
