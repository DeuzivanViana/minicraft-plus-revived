#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Entity;
class Level;

// TODO Remove this.
// IMPORTANT: This tile should never be used for anything, it only exists to allow tiles right next to the edge of the world to connect to it
class ConnectTile : public Tile {
public:
	ConnectTile();
	bool mayPass(Level* level, int x, int y, Entity* e) override;
	bool maySpawn() override;
};

} // namespace minicraft
