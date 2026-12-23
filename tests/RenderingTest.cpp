#include "TestFramework.h"

#include "minicraft/core/Updater.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/tile/Tile.h"
#include "platform/Platform.h"

using namespace minicraft;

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
		uint64_t hash = 14695981039346656037ULL;
		for (int pixel : image->getPixels()) hash = (hash ^ static_cast<uint32_t>(pixel)) * 1099511628211ULL;
		reference.check("level" + std::to_string(depth), std::to_string(hash));
	}
	LevelGen::fixedTileSeed = Long();
}
