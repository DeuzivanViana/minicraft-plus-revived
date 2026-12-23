#pragma once

#include "minicraft/item/Item.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Level;
class Player;
class Tile;

class FishingRodItem : public Item {
public:
	static ArrayList<Item*>* getAllInstances();

private:
	int uses = 0; // The more uses, the higher the chance of breaking

public:
	int level = 0; // The higher the level the lower the chance of breaking

private:
	Random* random = nullptr;

	/* These numbers are a bit confusing, so here's an explanation
	 * If you want to know the percent chance of a category (let's say tool, which is third)
	 * You have to subtract 1 + the "tool" number from the number before it (for the first number subtract from 100)*/
	static Array<Array<int>> LEVEL_CHANCES;
	static Array<String> LEVEL_NAMES;

public:
	explicit FishingRodItem(int level);
	static int getChance(int idx, int level);
	bool interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) override;
	bool canAttack() override;
	bool isDepleted() override;
	Item* copy() override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
