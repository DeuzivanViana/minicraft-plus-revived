#include "minicraft/level/tile/InfiniteFallTile.h"

#include "minicraft/core/Game.h"
#include "minicraft/entity/Arrow.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/AirWizard.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/level/Level.h"

namespace minicraft {

InfiniteFallTile::InfiniteFallTile(String name) : Tile(name, (SpriteAnimation*)nullptr) {}

void InfiniteFallTile::render(Screen* screen, Level* level, int x, int y) {}

bool InfiniteFallTile::tick(Level* level, int xt, int yt) {
	return false;
}

bool InfiniteFallTile::mayPass(Level* level, int x, int y, Entity* e) {
	return instanceOf<AirWizard>(e) || instanceOf<Arrow>(e)
		   || (instanceOf<Player>(e) && Game::isMode(u"minicraft.settings.mode.creative"_s));
}

} // namespace minicraft
