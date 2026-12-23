#pragma once

#include "minicraft/entity/furniture/Furniture.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Item;
class Player;

class KnightStatue : public Furniture {
	int touches = 0; // >= 0
	int bossHealth = 0;

public:
	explicit KnightStatue(int health);
	bool interact(Player* player, Item* heldItem, Direction* attackDir) override;
	void tryPush(Player* player) override;
	Furniture* copy() override;
	int getBossHealth();
};

} // namespace minicraft
