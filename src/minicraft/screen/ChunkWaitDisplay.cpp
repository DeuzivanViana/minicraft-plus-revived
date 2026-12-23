#include "minicraft/screen/ChunkWaitDisplay.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/level/Level.h"

namespace minicraft {

ChunkWaitDisplay::ChunkWaitDisplay() : Display(false, false) {
	hudSheet = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Gui, u"hud"_s);
}

bool ChunkWaitDisplay::isNeeded() {
	Level* level = Game::levels[Game::currentLevel];
	Player* player = Game::player;
	return Renderer::readyToRenderGameplay && level != nullptr && player != nullptr && player->getLevel() == level && !player->isRemoved()
		&& !level->isAreaReady(player->x >> 4, player->y >> 4);
}

void ChunkWaitDisplay::tick(InputHandler* input) {
	if (isNeeded()) {
		time = 0;
		Game::levels[Game::currentLevel]->loadChunksAround(Game::player->x >> 4, Game::player->y >> 4);
	} else if (++time == DURATION) {
		Game::setDisplay(nullptr);
	}
}

void ChunkWaitDisplay::render(Screen* screen) {
	for (int x = 0; x * 8 < Screen::w; x++) {
		for (int y = 0; y * 8 < Screen::h; y++) {
			if (y + x % 2 * 2 + x / 3 >= time * 2) { // The order of the level transition
				screen->render(x * 8, y * 8, 5, 2, 0, hudSheet->getSheet());
			}
		}
	}
}

} // namespace minicraft
