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

class SummonItem : public StackableItem {
public:
	static ArrayList<Item*>* getAllInstances();

private:
	String mob;
	SummonItem(String name, SpriteLinker::LinkedSprite* sprite, String mob);
	SummonItem(String name, SpriteLinker::LinkedSprite* sprite, int count, String mob);

public:
	/**
	 * What happens when the player uses the item on a tile
	 */
	bool interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) override;
	bool interactsWithWorld() override;
	SummonItem* copy() override;

private:
	/**
	 * Checks if the specified tile is in the 7x7 area at the center of the level.
	 */
	static bool isInArena(int xt, int yt, Level* level);

public:
	using StackableItem::interactOn;
};

} // namespace minicraft
