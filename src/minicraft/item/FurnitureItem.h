#pragma once

#include "minicraft/item/Item.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Furniture;
class Level;
class Player;
class Tile;

class FurnitureItem : public Item {
public:
	static ArrayList<Item*>* getAllInstances();
	Furniture* furniture = nullptr; // The furniture of this item
	bool placed = false;            // Value if the furniture has been placed or not.
	explicit FurnitureItem(Furniture* furniture);

	/**
	 * Determines if you can attack enemies with furniture (you can't)
	 */
	bool canAttack() override;

	/**
	 * What happens when you press the "Attack" key with the furniture in your hands
	 */
	bool interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) override;
	bool isDepleted() override;
	FurnitureItem* copy() override;
};

} // namespace minicraft
