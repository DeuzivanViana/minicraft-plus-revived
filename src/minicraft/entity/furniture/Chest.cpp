#include "minicraft/entity/furniture/Chest.h"

#include "minicraft/core/CrashHandler.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/Level.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/saveload/Load.h"
#include "minicraft/screen/ContainerDisplay.h"
#include "minicraft/screen/Display.h"

namespace minicraft {

Chest::Chest() : Chest(u"Chest"_s) {}

Chest::Chest(String name) : Chest(name, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"chest"_s)) {}

Chest::Chest(String name, SpriteLinker::LinkedSprite* itemSprite)
	: Furniture(name, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"chest"_s), itemSprite, 3, 3) { // Name of the chest

	inventory = new Inventory(); // Initialize the inventory.
}

bool Chest::use(Player* player) {
	if (Host::isInUse(this)) { // The menu of a chest expects that only its player changes the chest.
		Game::notifications->add(Localization::getLocalized(u"minicraft.notification.chest_in_use"_s, Array<Object*>()));
		return true;
	}
	Game::setDisplay(new ContainerDisplay(player, this));
	return true;
}

void Chest::populateInvRandom(Random* random, String lootTable, int depth) {
	// depth is unused
	try {
		Array<String> lines = Load::loadFile(u"/resources/data/chestloot/"_s + lootTable + u".txt"_s)->toArray(Array<String>(0));

		for (String line : lines) {
			//System.out.println(line);
			Array<String> data = line.split(u","_s);
			if (!line.startsWith(u":"_s)) {
				inventory->tryAdd(
					random, Integer::parseInt(data[0]), Items::get(data[1]), data.length < 3 ? 1 : Integer::parseInt(data[2]));
			} else if (inventory->invSize() == 0) {
				// Adds the "fallback" items to ensure there's some stuff
				Array<String> fallbacks = line.substring(1).split(u":"_s);
				for (String item : fallbacks) {
					inventory->add(Items::get(item.split(u","_s)[0]), Integer::parseInt(item.split(u","_s)[1]));
				}
			}
		}
	} catch (IOException* e) {
		(void)e;
		CrashHandler::errorHandle(e, new CrashHandler::ErrorInfo(u"Loot table"_s, CrashHandler::ErrorInfo::ErrorType::REPORT,
										 u"Couldn't read loot table \""_s + lootTable + u".txt\""_s));
	}
}

bool Chest::interact(Player* player, Item* item, Direction* attackDir) {
	if (inventory->invSize() == 0) {
		return Furniture::interact(player, item, attackDir);
	}
	return false;
}

Inventory* Chest::getInventory() {
	return inventory;
}

void Chest::die() {
	if (level != nullptr) {
		List<Item*>* items = inventory->getItems();
		level->dropItem(x, y, items->toArray(newArray<Item*>(0)));
	}
	Furniture::die();
}

} // namespace minicraft
