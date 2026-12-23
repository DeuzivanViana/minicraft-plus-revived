#pragma once

#include "minicraft/entity/ItemHolder.h"
#include "minicraft/entity/furniture/Furniture.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Inventory;
class Item;
class Player;

class Chest : public Furniture, public ItemHolder {
	Inventory* inventory = nullptr; // Inventory of the chest

public:
	Chest();
	explicit Chest(String name);

	/**
	 * Creates a chest with a custom name.
	 * @param name Name of chest.
	 */
	Chest(String name, SpriteLinker::LinkedSprite* itemSprite);

	/**
	 * This is what occurs when the player uses the "Menu" command near this
	 */
	bool use(Player* player) override;
	void populateInvRandom(Random* random, String lootTable, int depth);
	bool interact(Player* player, Item* item, Direction* attackDir) override;
	Inventory* getInventory() override;
	void die() override;
};

} // namespace minicraft
