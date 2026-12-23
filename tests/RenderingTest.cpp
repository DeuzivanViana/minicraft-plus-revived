#include "TestFramework.h"

#include "minicraft/core/Updater.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/tile/Tile.h"
#include "platform/Platform.h"

using namespace minicraft;

static std::string hashImage(platform::Image* image) {
	uint64_t hash = 14695981039346656037ULL;
	for (int pixel : image->getPixels()) hash = (hash ^ static_cast<uint32_t>(pixel)) * 1099511628211ULL;
	return std::to_string(hash);
}

TEST(rendering_matches_reference) {
	test::Reference reference("frames.txt");
	LevelGen::fixedTileSeed = Long(int64_t(99));
	LevelGen::generateChunk(new ChunkManager(), 0, 0, LevelGen::SURFACE_LEVEL, 7); // Sets the noise that chooses the trees.
	Updater::tickCount = 0;
	Updater::pastDay1 = true;
	Tile::tickCount = 0;
	for (int depth = LevelGen::DUNGEON_LEVEL; depth <= LevelGen::SKY_LEVEL; depth++) {
		auto* level = new Level(128, 128, int64_t(7), depth, nullptr, false);
		for (int x = 0; x < 2; x++)
			for (int y = 0; y < 2; y++)
				level->chunkManager->publishChunk(LevelGen::createChunk(x, y, depth, 7));
		auto* image = new platform::Image(Screen::w, Screen::h);
		auto* screen = new Screen(image);
		screen->clear(0);
		level->renderBackground(screen, 850, 901);
		level->renderLight(screen, 850, 901, 8);
		screen->overlay(depth + 3, 850, 901);
		screen->flush();
		reference.check("level" + std::to_string(depth), hashImage(image));
	}
	LevelGen::fixedTileSeed = Long();
}

TEST(lights_match_reference) {
	test::Reference reference("lights.txt");
	Random random(3);
	Updater::tickCount = Updater::dayLength * 7 / 8; // In the night
	for (int lights : {1, 5, 40}) {
		for (int depth : {0, 3}) {
			auto* image = new platform::Image(Screen::w, Screen::h);
			auto* screen = new Screen(image);
			screen->clear(0x123456);
			for (int i = 0; i < 40; i++) screen->fillRect(random.nextInt(300), random.nextInt(200), 30, 30, random.nextInt(0xFFFFFF));
			for (int i = 0; i < lights; i++) screen->renderLight(random.nextInt(Screen::w / 8) * 8, random.nextInt(Screen::h / 8) * 8, 20 + random.nextInt(60));
			for (int i = 0; i < lights; i++) screen->renderLight(100 + i % 7 * 8, 60 + i / 7 * 8, 30 + i % 2); // A closed group
			screen->overlay(depth, 13, 7);
			screen->flush();
			reference.check("lights" + std::to_string(lights) + ",level" + std::to_string(depth), hashImage(image));
		}
	}
	Updater::tickCount = 0;
}
