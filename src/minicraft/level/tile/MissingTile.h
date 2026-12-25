#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

/**
 * Takes the place of a tile of a mod that is not installed. Nothing can pass or change it, so it is saved as it was loaded.
 * There is one for each name.
 */
class MissingTile : public Tile {
public:
	/** The most that can exist, because each one takes a tile id. A world with more is damaged. */
	static constexpr int MAX_COUNT = 4096;

	explicit MissingTile(String name);
	bool mayPass(Level* level, int x, int y, Entity* e) override;

	/** Returns the one with this name, which is created on the first use. Only for the thread of the game, while a world is loaded. */
	static Tile* get(String name);
	/** The missing tiles were removed from the list of tiles. */
	static void forgetAll();
};

} // namespace minicraft
