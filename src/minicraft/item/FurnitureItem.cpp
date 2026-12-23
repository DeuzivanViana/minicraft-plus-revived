#include "minicraft/item/FurnitureItem.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/furniture/Bed.h"
#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/entity/furniture/Composter.h"
#include "minicraft/entity/furniture/Crafter.h"
#include "minicraft/entity/furniture/DungeonChest.h"
#include "minicraft/entity/furniture/Furniture.h"
#include "minicraft/entity/furniture/Lantern.h"
#include "minicraft/entity/furniture/Spawner.h"
#include "minicraft/entity/furniture/Tnt.h"
#include "minicraft/entity/mob/Cow.h"
#include "minicraft/entity/mob/Creeper.h"
#include "minicraft/entity/mob/Knight.h"
#include "minicraft/entity/mob/MobAi.h"
#include "minicraft/entity/mob/Pig.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/mob/Sheep.h"
#include "minicraft/entity/mob/Skeleton.h"
#include "minicraft/entity/mob/Slime.h"
#include "minicraft/entity/mob/Snake.h"
#include "minicraft/entity/mob/Zombie.h"
#include "minicraft/item/DyeItem.h"
#include "minicraft/item/Item.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"

namespace minicraft {

ArrayList<Item*>* FurnitureItem::getAllInstances() {
	ArrayList<Item*>* items = new ArrayList<Item*>();

	/// There should be a spawner for each level of mob, or at least make the level able to be changed.
	items->add(new FurnitureItem(new Spawner(new Cow())));
	items->add(new FurnitureItem(new Spawner(new Pig())));
	items->add(new FurnitureItem(new Spawner(new Sheep())));
	items->add(new FurnitureItem(new Spawner(new Slime(1))));
	items->add(new FurnitureItem(new Spawner(new Zombie(1))));
	items->add(new FurnitureItem(new Spawner(new Creeper(1))));
	items->add(new FurnitureItem(new Spawner(new Skeleton(1))));
	items->add(new FurnitureItem(new Spawner(new Snake(1))));
	items->add(new FurnitureItem(new Spawner(new Knight(1))));

	items->add(new FurnitureItem(new Chest()));
	items->add(new FurnitureItem(new DungeonChest((Random*)nullptr, true)));

	// Add the various types of crafting furniture
	for (Crafter::Type* type : Crafter::Type::values()) {
		items->add(new FurnitureItem(new Crafter(type)));
	}

	// Add the various lanterns
	for (Lantern::Type* type : Lantern::Type::values()) {
		items->add(new FurnitureItem(new Lantern(type)));
	}

	// Add the various colors of bed
	for (DyeItem::DyeColor* color : DyeItem::DyeColor::values()) {
		items->add(new FurnitureItem(new Bed(color)));
	}

	items->add(new FurnitureItem(new Tnt()));
	items->add(new FurnitureItem(new Composter()));

	return items;
}

FurnitureItem::FurnitureItem(Furniture* furniture) : Item(furniture->name, furniture->itemSprite) {
	this->furniture = furniture; // Assigns the furniture to the item
	placed = false;
}

bool FurnitureItem::canAttack() {
	return false;
}

bool FurnitureItem::interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) {
	if (tile->mayPass(level, xt, yt, furniture)) { // If the furniture can go on the tile
		Sound::play(u"craft"_s);

		// Placed furniture's X and Y positions
		furniture->x = (xt << 4) + 8;
		furniture->y = (yt << 4) + 8;

		level->add(furniture); // Adds the furniture to the world
		if (Game::isMode(u"minicraft.settings.mode.creative"_s)) {
			furniture = furniture->copy();
		} else {
			placed = true;
		} // The value becomes true, which removes it from the player's active item

		return true;
	}
	return false;
}

bool FurnitureItem::isDepleted() {
	return placed;
}

FurnitureItem* FurnitureItem::copy() {
	// in case the item is a spawner, it will use the sprite position (sx, sy)
	// instead if it is not, the constructor will obtain said sprite
	return new FurnitureItem(furniture->copy());
}

} // namespace minicraft
