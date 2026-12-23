#pragma once

#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Level;
class Player;
class Tile;

class WateringCanItem : public Item {
public:
	static ArrayList<Item*>* getAllInstances();

private:
	static SpriteLinker::LinkedSprite* sprite;
	static SpriteLinker::LinkedSprite* spriteFilled;
	static SpriteLinker::LinkedSprite* particleSprite;
	static Array<SpriteLinker::LinkedSprite*> spriteSplash;

public:
	int CAPACITY = 1800;
	int content = 0;

private:
	int renderingTick = 0;

public:
	explicit WateringCanItem(String name);
	bool interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) override;

private:
	void updateSprite();

public:
	String getData() override;
	Item* copy() override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
