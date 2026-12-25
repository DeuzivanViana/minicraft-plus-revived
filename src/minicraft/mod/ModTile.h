#pragma once

#include "minicraft/level/tile/Tile.h"

namespace minicraft {

/** A tile that is described in the `tiles.json` of a mod. */
class ModTile : public Tile {
public:
	/** Something that falls when the tile is broken. */
	struct Drop {
		String item;
		int min = 1, max = 1;
	};

	struct Properties {
		bool solid = true;
		int light = 0;
		ToolType* tool = nullptr; // Null: anything breaks it.
		int health = 20;
		String leaves;            // The tile that takes its place
		String behind;            // The tile that is seen through its texture, or null
		Array<Drop> drops;
	};

private:
	Properties properties;

public:
	ModTile(String name, const Properties& properties);
	void render(Screen* screen, Level* level, int x, int y) override;
	bool mayPass(Level* level, int x, int y, Entity* e) override;
	int getLightRadius(Level* level, int x, int y) override;
	bool hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) override;
	void hurt(Level* level, int x, int y, int dmg) override;
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;
};

} // namespace minicraft
