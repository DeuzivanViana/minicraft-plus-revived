#pragma once

#include "dev/Runtime.h"

namespace minicraft {
class Tile;
}

namespace dev {

/** Changes blocks of the current level and remembers how to undo it. */
class TileEditor {
public:
	/** Starts a new change. The blocks that are placed until the next call are undone together. */
	static void begin();
	/** Fills the area between two blocks, both included, in any order. */
	static void fill(int x0, int y0, int x1, int y1, minicraft::Tile* tile);
	static bool canUndo();
	static void undo();
};

} // namespace dev
