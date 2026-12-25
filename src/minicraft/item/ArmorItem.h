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

class ArmorItem : public StackableItem {
public:
	static ArrayList<Item*>* getAllInstances();

private:
	float armor = 0;
	int staminaCost = 0;

public:
	int level = 0;

private:
	ArmorItem(String name, SpriteLinker::LinkedSprite* sprite, int count, float health, int level);

public:
	/**
	 * @param health The part of the armor bar that it fills
	 * @param level How much damage each point of armor absorbs, less one
	 */
	ArmorItem(String name, SpriteLinker::LinkedSprite* sprite, float health, int level);
	bool interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) override;
	bool interactsWithWorld() override;
	ArmorItem* copy() override;
	using StackableItem::interactOn;
};

} // namespace minicraft
