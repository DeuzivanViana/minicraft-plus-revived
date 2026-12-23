#pragma once

#include "minicraft/entity/furniture/Furniture.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Item;
class Player;

class Composter : public Furniture {
	static SpriteLinker::LinkedSprite* sprite;
	static SpriteLinker::LinkedSprite* spriteFilled;
	static SpriteLinker::LinkedSprite* spriteFull;
	static SpriteLinker::LinkedSprite* itemSprite;
	static constexpr int MAX_COMPOST = 7;
	int compost = 0;

public:
	Composter();
	bool interact(Player* player, Item* item, Direction* attackDir) override;

private:
	void refreshStatus();

public:
	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
