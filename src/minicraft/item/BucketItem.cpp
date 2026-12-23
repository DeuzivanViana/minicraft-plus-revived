#include "minicraft/item/BucketItem.h"

#include "minicraft/core/CrashHandler.h"
#include "minicraft/core/Game.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

ArrayList<Item*>* BucketItem::getAllInstances() {
	ArrayList<Item*>* items = new ArrayList<Item*>();

	for (BucketItem::Fill* fill : BucketItem::Fill::values()) {
		items->add(new BucketItem(fill));
	}

	return items;
}

BucketItem::Fill* BucketItem::getFilling(Tile* tile) {
	for (BucketItem::Fill* fill : BucketItem::Fill::values()) {
		if (fill->contained->id == tile->id) {
			return fill;
		}
	}

	return nullptr;
}

BucketItem::BucketItem(BucketItem::Fill* fill) : BucketItem(fill, 1) {}

BucketItem::BucketItem(BucketItem::Fill* fill, int count)
	: StackableItem(fill->toString() + u" Bucket"_s,
		  new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, fill == BucketItem::Fill::Empty  ? u"bucket"_s
																		 : fill == BucketItem::Fill::Lava ? u"lava_bucket"_s
																										  : u"water_bucket"_s),
		  count) {
	this->filling = fill;
}

bool BucketItem::interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) {
	BucketItem::Fill* fill = getFilling(tile);
	if (fill == nullptr) {
		return false;
	}

	if (filling != BucketItem::Fill::Empty) {
		if (fill == BucketItem::Fill::Empty) {
			level->setTile(xt, yt, filling->contained);
			if (!Game::isMode(u"minicraft.settings.mode.creative"_s)) {
				player->activeItem = editBucket(player, BucketItem::Fill::Empty);
			}
			return true;
		} else if (fill == BucketItem::Fill::Lava && filling == BucketItem::Fill::Water) {
			level->setTile(xt, yt, Tiles::get(u"Obsidian"_s));
			if (!Game::isMode(u"minicraft.settings.mode.creative"_s)) {
				player->activeItem = editBucket(player, BucketItem::Fill::Empty);
			}
			return true;
		}
	} else { // This is an empty bucket
		level->setTile(xt, yt, Tiles::get(u"hole"_s));
		if (!Game::isMode(u"minicraft.settings.mode.creative"_s)) {
			player->activeItem = editBucket(player, fill);
		}
		return true;
	}

	return false;
}

BucketItem* BucketItem::editBucket(Player* player, BucketItem::Fill* newFill) {
	if (count == 0) {
		return nullptr;
	} // This honestly should never happen...
	if (count == 1) {
		return new BucketItem(newFill);
	}

	// This item object is a stack of buckets.
	count--;
	player->tryAddToInvOrDrop(new BucketItem(newFill));
	return this;
}

bool BucketItem::equals(Item* other) {
	return StackableItem::equals(other) && filling == cast<BucketItem>(other)->filling;
}

int BucketItem::hashCode() {
	return StackableItem::hashCode() + filling->offset * 31;
}

BucketItem* BucketItem::copy() {
	return new BucketItem(filling, count);
}

BucketItem::Fill* BucketItem::Fill::Empty = nullptr;
BucketItem::Fill* BucketItem::Fill::Water = nullptr;
BucketItem::Fill* BucketItem::Fill::Lava = nullptr;

Array<BucketItem::Fill*> BucketItem::Fill::values() {
	return {Empty, Water, Lava};
}

BucketItem::Fill* BucketItem::Fill::valueOf(String name) {
	return enumValueOf(values(), name);
}

void BucketItem::Fill::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Tiles::initClass();
	Logging::initClass();
	CrashHandler::ErrorInfo::ErrorType::initClass();

	Empty = new BucketItem::Fill(u"Empty"_s, 0, Tiles::get(u"hole"_s), 2);
	Water = new BucketItem::Fill(u"Water"_s, 1, Tiles::get(u"water"_s), 0);
	Lava = new BucketItem::Fill(u"Lava"_s, 2, Tiles::get(u"lava"_s), 1);
}

BucketItem::Fill::Fill(String enumName, int enumOrdinal, Tile* contained, int offset) : Enum(enumName, enumOrdinal) {
	this->contained = contained;
	this->offset = offset;
}

} // namespace minicraft
