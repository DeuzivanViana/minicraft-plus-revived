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
class SpriteAnimation;

class WallTile : public Tile {
	static SpriteAnimation* wood;
	static SpriteAnimation* stone;
	static SpriteAnimation* obsidian;
	static constexpr String obrickMsg = u"minicraft.notification.defeat_air_wizard_first"_s;

protected:
	Tile::Material* type = nullptr;

public:
	explicit WallTile(Tile::Material* type);
	WallTile(Tile::Material* type, String name);
	bool mayPass(Level* level, int x, int y, Entity* e) override;
	bool hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) override;
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;
	void hurt(Level* level, int x, int y, int dmg) override;
	bool tick(Level* level, int xt, int yt) override;
	String getName(int data) override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
