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

class DevItem : public StackableItem {
public:
	static ArrayList<Item*>* getAllInstances();

private:
	int staminaCost = 0; // The amount of stamina it costs to consume.
	String name;
	DevItem(String name, SpriteLinker::LinkedSprite* sprite);
	DevItem(String name, SpriteLinker::LinkedSprite* sprite, int count);

public:
	/**
	 * What happens when the player uses the item on a tile
	 */
	bool interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) override;
	bool interactsWithWorld() override;
	DevItem* copy() override;
	using StackableItem::interactOn;
};

} // namespace minicraft
