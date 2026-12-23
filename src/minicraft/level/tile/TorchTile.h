#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Item;
class Level;
class Player;
class Screen;

class TorchTile : public Tile {
public:
	TorchTile();
	bool connectsToSand(Level* level, int x, int y) override;
	bool connectsToFluid(Level* level, int x, int y) override;
	bool connectsToGrass(Level* level, int x, int y) override;
	void render(Screen* screen, Level* level, int x, int y) override;
	int getLightRadius(Level* level, int x, int y) override;
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;
};

} // namespace minicraft
