#pragma once

#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Entity;
class Furniture;
class Item;
class Player;

class DungeonChest : public Chest {
	static SpriteLinker::LinkedSprite* openSprite;
	static SpriteLinker::LinkedSprite* lockSprite;
	bool isLocked_ = false;

public:
	/**
	 * Creates a custom chest with the name Dungeon Chest.
	 * @param random Populate the inventory of the DungeonChest using the loot table system with the given `Random` provider.
	 *    `null` if populating the inventory is not intended.
	 */
	explicit DungeonChest(Random* random);
	DungeonChest(Random* random, bool unlocked);
	Furniture* copy() override;
	bool use(Player* player) override;

	/**
	 * Populate the inventory of the DungeonChest using the loot table system.
	 */
	void populateInv(Random* random);
	bool isLocked();
	void setLocked(bool locked);

	/**
	 * what happens if the player tries to push a Dungeon Chest.
	 */
	void touchedBy(Entity* entity) override;
	bool interact(Player* player, Item* item, Direction* attackDir) override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
