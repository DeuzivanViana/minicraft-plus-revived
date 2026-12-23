#pragma once

#include "minicraft/level/tile/WallTile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Item;
class Level;
class Player;
class SpriteAnimation;

class BossWallTile : public WallTile {
	static SpriteAnimation* obsidian;
	static constexpr String wallMsg = u"minicraft.notification.defeat_obsidian_knight_first"_s;

public:
	BossWallTile();
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
