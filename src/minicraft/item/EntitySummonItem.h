#pragma once

#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/StackableItem.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Entity;
class Item;
class Level;
class Player;
class Tile;

class EntitySummonItem : public StackableItem {
public:
	static ArrayList<Item*>* getAllInstances();

private:
	Function<Direction*, Entity*>* entitySupplier = nullptr;

public:
	EntitySummonItem(String name, SpriteLinker::LinkedSprite* sprite, Function<Direction*, Entity*>* entitySupplier);
	bool interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) override;
	bool interactsWithWorld() override;
	StackableItem* copy() override;
	using StackableItem::interactOn;
};

} // namespace minicraft
