#include "TestFramework.h"

#include "minicraft/level/ChunkGenerator.h"
#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"

using namespace minicraft;

static std::string hashChunk(ChunkManager* map, int chunkX, int chunkY) {
	uint64_t hash = 14695981039346656037ULL;
	for (int y = 0; y < ChunkManager::CHUNK_SIZE; y++) {
		for (int x = 0; x < ChunkManager::CHUNK_SIZE; x++) {
			int tileX = chunkX * ChunkManager::CHUNK_SIZE + x, tileY = chunkY * ChunkManager::CHUNK_SIZE + y;
			for (int value : {static_cast<int>(map->getTile(tileX, tileY)->id), map->getData(tileX, tileY)})
				hash = (hash ^ static_cast<uint64_t>(value)) * 1099511628211ULL;
		}
	}
	return std::to_string(hash);
}

/** Calls the function with each chunk of the reference and its name. */
template<class Function> static void forEachReferenceChunk(Function function) {
	constexpr int CHUNKS[][2] = {{-3, 2}, {0, 0}, {5, -7}};
	LevelGen::fixedTileSeed = Long(int64_t(99));
	for (int64_t seed : {int64_t(1), int64_t(77), int64_t(-5)})
		for (int level = LevelGen::DUNGEON_LEVEL; level <= LevelGen::SKY_LEVEL; level++)
			for (auto& [x, y] : CHUNKS)
				function(seed, level, x, y,
					"seed" + std::to_string(seed) + ",level" + std::to_string(level) + ",chunk" + std::to_string(x) + "," + std::to_string(y));
	LevelGen::fixedTileSeed = Long();
}

TEST(created_chunk_matches_reference) {
	test::Reference reference("chunks.txt");
	forEachReferenceChunk([&](int64_t seed, int level, int x, int y, const std::string& name) {
		auto* map = new ChunkManager();
		map->publishChunk(LevelGen::createChunk(x, y, level, seed));
		CHECK_EQUAL(map->getChunkStage(x, y), int(ChunkManager::CHUNK_STAGE_UNFINISHED_STAIRS));
		reference.check(name, hashChunk(map, x, y));
	});
}

TEST(parallel_generation_matches_reference) {
	test::Reference reference("chunks.txt");
	auto* maps = new ArrayList<ChunkManager*>();
	forEachReferenceChunk([&](int64_t seed, int level, int x, int y, const std::string&) {
		auto* map = new ChunkManager();
		maps->add(map);
		ChunkGenerator::request(map, x, y, level, seed);
	});
	LevelGen::fixedTileSeed = Long(int64_t(99));
	ChunkGenerator::waitUntilIdle();
	int next = 0;
	forEachReferenceChunk([&](int64_t, int, int x, int y, const std::string& name) { reference.check(name, hashChunk(maps->get(next++), x, y)); });
}

/** Calls `loadChunksAround` until the area is ready, and returns the longest call in nanoseconds. */
static int64_t loadArea(Level* level, int tileX, int tileY) {
	int64_t longest = 0, start = System::nanoTime();
	do {
		int64_t callStart = System::nanoTime();
		level->loadChunksAround(tileX, tileY);
		longest = Math::max(longest, System::nanoTime() - callStart);
		CHECK(System::nanoTime() - start < 60'000'000'000);
		Thread::sleep(1);
	} while (!level->isAreaReady(tileX, tileY));
	return longest;
}

TEST(chunks_link_stairs) {
	auto* sky = new Level(128, 128, int64_t(3), LevelGen::SKY_LEVEL, nullptr, false);
	auto* surface = new Level(128, 128, int64_t(4), LevelGen::SURFACE_LEVEL, sky, false);
	auto* mines = new Level(128, 128, int64_t(5), -1, surface, false);
	loadArea(surface, 500, 500);
	loadArea(mines, 500, 500);
	int stairs = 0;
	constexpr int S = ChunkManager::CHUNK_SIZE;
	for (int x = 500 - 3 * S; x < 500 + 3 * S; x++) {
		for (int y = 500 - 3 * S; y < 500 + 3 * S; y++) {
			if (mines->chunkManager->getChunkStage(Math::floorDiv(x, S), Math::floorDiv(y, S)) != ChunkManager::CHUNK_STAGE_DONE) continue;
			bool down = surface->getTile(x, y) == Tiles::get(u"Stairs Down"_s);
			CHECK_EQUAL(mines->getTile(x, y) == Tiles::get(u"Stairs Up"_s), down);
			stairs += down;
		}
	}
	CHECK(stairs > 0);
}

TEST(teleport_tick_is_short) {
	auto* sky = new Level(128, 128, int64_t(3), LevelGen::SKY_LEVEL, nullptr, false);
	auto* surface = new Level(128, 128, int64_t(4), LevelGen::SURFACE_LEVEL, sky, false);
	loadArea(surface, 0, 0);
	double longest = static_cast<double>(loadArea(surface, 1000, -1000)) / 1e6;
	std::printf("  longest call: %.1f ms\n", longest);
	CHECK(longest < 16);
}
