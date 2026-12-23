#include "minicraft/level/tile/ConnectTile.h"

#include "minicraft/entity/Entity.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/Level.h"

namespace minicraft {

ConnectTile::ConnectTile() : Tile(u"connector tile"_s, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"missing_tile"_s)) {}

bool ConnectTile::mayPass(Level* level, int x, int y, Entity* e) {
	return false;
}

bool ConnectTile::maySpawn() {
	return false;
}

} // namespace minicraft
