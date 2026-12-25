#include "minicraft/level/tile/entity/SignTileEntity.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/level/Level.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/screen/SignDisplayMenu.h"

namespace minicraft {

SignTileEntity::SignTileEntity() : Entity(8, 8) {}

void SignTileEntity::render(Screen* screen) {}

bool SignTileEntity::isSolid() {
	return false;
}

void SignTileEntity::tick() {
	Host::forEachPlayer([this]() { showTo(); });
}

void SignTileEntity::showTo() {
	int xt = x >> 4;
	int yt = y >> 4;
	if (Game::levels[Game::currentLevel] == level && Game::player->x >> 4 == xt && Game::player->y >> 4 == yt) {
		if (Renderer::signDisplayMenu == nullptr || Renderer::signDisplayMenu->differsFrom(level->depth, xt, yt)) {
			Renderer::signDisplayMenu = new SignDisplayMenu(level, xt, yt);
		}
	} else {
		if (Renderer::signDisplayMenu != nullptr && Renderer::signDisplayMenu->matches(level->depth, xt, yt)) {
			Renderer::signDisplayMenu = nullptr;
		}
	}
}

} // namespace minicraft
