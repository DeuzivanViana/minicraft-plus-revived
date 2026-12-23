#pragma once

#include "dev/Runtime.h"

namespace minicraft {
class Level;
class Tile;
} // namespace minicraft

namespace dev {

/** The average color of each kind of block, for the map. */
class TileColors {
public:
	/** Returns the color as ARGB. The block at the position is drawn once to find it. */
	static unsigned int get(minicraft::Tile* tile, minicraft::Level* level, int x, int y);
};

} // namespace dev
