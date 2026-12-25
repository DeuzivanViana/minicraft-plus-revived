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
	int left = -1; // How many hits are left after it was worn, or -1 if it is new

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
	/** Lets a player who wears none wear this one. Returns false if there is no stamina for it. */
	bool putOn(Player* player, bool isFree = false);
	/** Takes the armor of a player, which keeps its damage. Returns null if there is none. Only mods do this. */
	static ArmorItem* takeOff(Player* player);
	bool isWorn() { return left >= 0; }
	/** The part of its hits that are left, from 0 to 1. */
	double getLeft();
	/** Worn armor is never put on a stack, because each has its own damage. */
	bool stacksWith(Item* other) override;
	String getData() override;
	/** Reads what `getData` adds for worn armor. */
	void readWear(String text);
	ArmorItem* copy() override;
	using StackableItem::interactOn;
};

} // namespace minicraft
