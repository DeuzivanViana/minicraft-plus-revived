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

class DoorTile : public Tile {
protected:
	Tile::Material* type = nullptr;

private:
	SpriteAnimation* closedSprite = nullptr;
	SpriteAnimation* openSprite = nullptr;

public:
	explicit DoorTile(Tile::Material* type);
	DoorTile(Tile::Material* type, String name);
	void render(Screen* screen, Level* level, int x, int y) override;
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;
	bool hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) override;
	bool mayPass(Level* level, int x, int y, Entity* e) override;
	using Tile::hurt;
};

} // namespace minicraft
