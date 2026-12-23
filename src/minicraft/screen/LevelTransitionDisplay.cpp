#include "minicraft/screen/LevelTransitionDisplay.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/Level.h"
#include "minicraft/screen/ChunkWaitDisplay.h"

namespace minicraft {

LevelTransitionDisplay::LevelTransitionDisplay(int dir) : Display(false, false) {
	hudSheet = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Gui, u"hud"_s);
	this->dir = dir;
}

void LevelTransitionDisplay::tick(InputHandler* input) {
	if (time < DURATION / 2) { // Already generates the next level, so that it is ready when it is shown.
		int next = Math::floorMod(Game::currentLevel + dir, Game::levels.length);
		if (Game::levels[next] != nullptr) {
			Game::levels[next]->loadChunksAround(Game::player->x >> 4, Game::player->y >> 4);
		}
	} else if (time == DURATION / 2 && ChunkWaitDisplay::isNeeded()) {
		waiting = true;
		Game::levels[Game::currentLevel]->loadChunksAround(Game::player->x >> 4, Game::player->y >> 4);
		return;
	}
	waiting = false;

	time++; // Ticks up 2 times per tick
	if (time == DURATION / 2) {
		World::changeLevel(dir);
	} // When time equals 30, it will change the level
	if (time == DURATION) {
		Game::setDisplay(nullptr);
	} // When time equals 60, it will get out of this menu
}

void LevelTransitionDisplay::render(Screen* screen) {
	for (int x = 0; x < 200;
		x++) { // Loop however many times depending on the width (It's divided by 3 because the pixels are scaled up by 3)
		for (int y = 0; y < 150;
			y++) { // Loop however many times depending on the height (It's divided by 3 because the pixels are scaled up by 3)
			int dd = (y + x % 2 * 2 + x / 3) - time * 2; // Used as part of the positioning.
			if (waiting || (dd < 0 && dd > -30)) {
				if (dir > 0) {
					screen->render(x * 8, y * 8, 5, 2, 0, hudSheet->getSheet());
				} else {
					// If the direction is upwards then render the squares going up

					screen->render(x * 8, Screen::h - y * 8 - 8, 5, 2, 0, hudSheet->getSheet());
				} // If the direction is negative, then the squares will go down.
			}
		}
	}
}

} // namespace minicraft
