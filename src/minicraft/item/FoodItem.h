#pragma once

#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/StackableItem.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Item;
class Level;
class Player;
class Tile;

class FoodItem : public StackableItem {
public:
	static ArrayList<Item*>* getAllInstances();

private:
	int feed = 0;                         // The amount of hunger the food "satisfies" you by.
	static constexpr int staminaCost = 2; // The amount of stamina it costs to consume the food.
	FoodItem(String name, SpriteLinker::LinkedSprite* sprite, int count, int feed);

public:
	FoodItem(String name, SpriteLinker::LinkedSprite* sprite, int feed);

	/**
	 * What happens when the player uses the item on a tile
	 */
	bool interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) override;
	bool interactsWithWorld() override;
	FoodItem* copy() override;
	using StackableItem::interactOn;
};

} // namespace minicraft
