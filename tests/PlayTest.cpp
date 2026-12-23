#include "TestFramework.h"
#include "TestWorld.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/Level.h"
#include "minicraft/screen/Display.h"

#include <SDL3/SDL_keycode.h>

using namespace minicraft;

/** Plays with random keys, which also opens and uses the menus of the game. */
static void playRandomly(const String& mode, int seed) {
	constexpr int KEYS[] = {SDLK_W, SDLK_A, SDLK_S, SDLK_D, SDLK_SPACE, SDLK_SPACE, SDLK_X, SDLK_C, SDLK_E, SDLK_Z, SDLK_V, SDLK_Q, SDLK_P, SDLK_UP,
		SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT, SDLK_RETURN, SDLK_ESCAPE, SDLK_LSHIFT, SDLK_I, SDLK_L, SDLK_M, SDLK_1, SDLK_F3};
	test::createWorld(u"random"_s);
	Settings::set(u"mode"_s, box(mode));
	Random random(seed);
	for (int tick = 0; tick < 3000; tick++) {
		int key = KEYS[random.nextInt(std::size(KEYS))];
		if (random.nextInt(3) == 0) Game::input->keyPressed(key);
		else Game::input->keyReleased(key);
		if (tick % 200 == 0) Game::player->activeItem = Items::getAll()->get(random.nextInt(Items::getAll()->size()))->copy();
		if (tick % 500 == 499) { // Another level, or far away
			Game::setDisplay(nullptr);
			if (random.nextBoolean()) Game::player->x += 5000;
			else World::scheduleLevelChange(random.nextBoolean() ? 1 : -1);
		}
		Updater::tick();
		if (tick % 10 == 0) Renderer::render();
		if (!Renderer::readyToRenderGameplay || !Game::running) break; // The keys left the world.
		if (Game::player->health <= 5) Game::player->health = 10;
	}
	Game::running = true;
	Game::input->releaseAll();
	Game::setDisplay(nullptr);
	Updater::tick();
}

TEST(random_survival_does_not_crash) { playRandomly(u"minicraft.settings.mode.survival"_s, 1); }
TEST(random_creative_does_not_crash) { playRandomly(u"minicraft.settings.mode.creative"_s, 2); }
