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

class ClothingItem : public StackableItem {
public:
	static ArrayList<Item*>* getAllInstances();

private:
	int playerCol = 0;
	ClothingItem(String name, SpriteLinker::LinkedSprite* sprite, int pcol);
	ClothingItem(String name, int count, SpriteLinker::LinkedSprite* sprite, int pcol);

public:
	// Put on clothes
	bool interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) override;
	bool interactsWithWorld() override;
	ClothingItem* copy() override;
	using StackableItem::interactOn;
};

} // namespace minicraft
