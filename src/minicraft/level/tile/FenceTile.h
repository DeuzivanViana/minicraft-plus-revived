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

class FenceTile : public Tile {
	static SpriteAnimation* wood;
	static SpriteAnimation* stone;
	static SpriteAnimation* obsidian;

protected:
	Tile::Material* type = nullptr;
	SpriteAnimation* top = nullptr;
	SpriteAnimation* bottom = nullptr;
	SpriteAnimation* left = nullptr;
	SpriteAnimation* right = nullptr;

public:
	bool connectUp = false;
	bool connectDown = false;
	bool connectLeft = false;
	bool connectRight = false;
	explicit FenceTile(Tile::Material* type);
	FenceTile(Tile::Material* type, String name);
	bool connectsToSand(Level* level, int x, int y) override;
	bool connectsToFluid(Level* level, int x, int y) override;
	bool connectsToGrass(Level* level, int x, int y) override;
	void updateConnections(Level* level, int x, int y);
	bool mayPass(Level* level, int x, int y, Entity* e) override;
	void render(Screen* screen, Level* level, int x, int y) override;
	bool hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) override;
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;
	void hurt(Level* level, int x, int y, int dmg) override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
