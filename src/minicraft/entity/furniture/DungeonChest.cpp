#include "minicraft/entity/furniture/DungeonChest.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/furniture/Furniture.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/particle/SmashParticle.h"
#include "minicraft/entity/particle/TextParticle.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/level/Level.h"

namespace minicraft {

SpriteLinker::LinkedSprite* DungeonChest::openSprite = nullptr;
SpriteLinker::LinkedSprite* DungeonChest::lockSprite = nullptr;

void DungeonChest::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();

	openSprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"dungeon_chest"_s);
	lockSprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"white_chest"_s);
}

DungeonChest::DungeonChest(Random* random) : DungeonChest(random, false) {}

DungeonChest::DungeonChest(Random* random, bool unlocked) : Chest(u"Dungeon Chest"_s) {
	if (random != nullptr) {
		populateInv(random);
	}

	setLocked(!unlocked);
}

Furniture* DungeonChest::copy() {
	return new DungeonChest((Random*)nullptr, !this->isLocked_);
}

bool DungeonChest::use(Player* player) {
	if (isLocked_) {
		bool activeKey = player->activeItem != nullptr && player->activeItem->equals(Items::get(u"Key"_s));
		bool invKey = player->getInventory()->count(Items::get(u"key"_s)) > 0;

		if (activeKey || invKey) { // If the player has a key...
			if (activeKey) {       // Remove activeItem
				StackableItem* key = cast<StackableItem>(player->activeItem);
				key->count--;
			} else { // Remove from inv
				player->getInventory()->removeItem(Items::get(u"key"_s));
			}

			isLocked_ = false;
			this->sprite = openSprite; // Set to the unlocked color

			level->add(new SmashParticle(x << 4, y << 4));
			level->add(new TextParticle(
				Localization::getLocalized(u"minicraft.text_particales.key_consumed"_s, Array<Object*>()), x, y, Color::RED));
			level->chestCount--;

			// If this is the last chest.
			if (level->chestCount == 0) {
				level->dropItem(x, y, 5, Array<Item*> {Items::get(u"Gold Apple"_s)});
			}

			return Chest::use(player); // the player unlocked the chest.
		}

		return false; // the chest is locked, and the player has no key.
	} else {
		return Chest::use(player);
	} // the chest was already unlocked.
}

void DungeonChest::populateInv(Random* random) {
	// Clear inventory.
	getInventory()->clearInv();

	// Populate inventory.
	populateInvRandom(random, u"dungeonchest"_s, 0);
}

bool DungeonChest::isLocked() {
	return isLocked_;
}

void DungeonChest::setLocked(bool locked) {
	this->isLocked_ = locked;

	// auto update sprite
	sprite = locked ? lockSprite : openSprite;
}

void DungeonChest::touchedBy(Entity* entity) {
	if (!isLocked_) {
		// can only be pushed if unlocked.
		Chest::touchedBy(entity);
	}
}

bool DungeonChest::interact(Player* player, Item* item, Direction* attackDir) {
	if (!isLocked_) {
		return Chest::interact(player, item, attackDir);
	}
	return false;
}

} // namespace minicraft
