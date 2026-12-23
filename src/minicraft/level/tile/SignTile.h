#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Item;
class Level;
class Mob;
class Player;
class Screen;

class SignTile : public Tile {
public:
	SignTile();
	bool connectsToSand(Level* level, int x, int y) override;
	bool connectsToFluid(Level* level, int x, int y) override;
	bool connectsToGrass(Level* level, int x, int y) override;
	void render(Screen* screen, Level* level, int x, int y) override;
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;
	bool hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) override;
	void onTileSet(Level* level, int x, int y) override;
	using Tile::hurt;
};

} // namespace minicraft
