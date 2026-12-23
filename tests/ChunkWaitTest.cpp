#include "TestFramework.h"
#include "TestWorld.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/level/Level.h"
#include "minicraft/screen/ChunkWaitDisplay.h"
#include "minicraft/screen/LevelTransitionDisplay.h"

using namespace minicraft;

static Level* currentLevel() { return Game::levels[Game::currentLevel]; }
static bool isPlayerAreaReady() { return currentLevel()->isAreaReady(Game::player->x >> 4, Game::player->y >> 4); }
static bool isPlaying() { return Game::getDisplay() == nullptr && Game::currentDisplay == nullptr; }

static void teleport(int tileX, int tileY) {
	Game::player->x = tileX * 16 + 8;
	Game::player->y = tileY * 16 + 8;
}

TEST(teleport_shows_cover_until_ready) {
	test::createWorld(u"cover"_s);
	test::tickUntil([] { return isPlayerAreaReady() && isPlaying(); });
	teleport(3000, 3000);
	Updater::tick();
	CHECK(instanceOf<ChunkWaitDisplay>(Game::currentDisplay));
	test::tickUntil([] {
		CHECK(isPlayerAreaReady() || instanceOf<ChunkWaitDisplay>(Game::currentDisplay));
		return isPlaying();
	});
	CHECK(isPlayerAreaReady());
}

TEST(time_stops_while_waiting) {
	test::createWorld(u"still"_s);
	test::tickUntil([] { return isPlayerAreaReady() && isPlaying(); });
	teleport(-2000, 1500);
	int time = Updater::tickCount;
	Updater::tick();
	Updater::tick();
	CHECK_EQUAL(Game::player->x, -2000 * 16 + 8);
	CHECK_EQUAL(Updater::tickCount, time + 1); // The tick in which the cover opens still counts, like with every menu.
}

TEST(level_change_waits_for_area) {
	test::createWorld(u"stairs"_s);
	test::tickUntil([] { return isPlayerAreaReady() && isPlaying(); });
	teleport(5000, 200);
	test::tickUntil([] { return isPlaying(); });
	World::scheduleLevelChange(-1);
	test::tickUntil([] { return Game::currentLevel == 2; });
	test::tickUntil([] {
		CHECK(isPlayerAreaReady() || instanceOf<LevelTransitionDisplay>(Game::currentDisplay));
		return isPlaying();
	});
	CHECK(isPlayerAreaReady());
}
