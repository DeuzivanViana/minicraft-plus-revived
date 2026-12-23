#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Entity;
class Item;
class Level;
class Mob;
class Player;
class Screen;
class SpriteAnimation;

class HardRockTile : public Tile {
	// Theoretically the full sprite should never be used, so we can use a placeholder
	static SpriteAnimation* topLvlSprite;
	static SpriteAnimation* undergroundLvlSprite;

public:
	explicit HardRockTile(String name);
	bool mayPass(Level* level, int x, int y, Entity* e) override;
	bool hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) override;
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;
	void hurt(Level* level, int x, int y, int dmg) override;
	void render(Screen* screen, Level* level, int x, int y) override;
	bool tick(Level* level, int xt, int yt) override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
