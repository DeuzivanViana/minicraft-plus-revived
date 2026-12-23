#include "TestFramework.h"

#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/tile/Tile.h"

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

TEST(chunks_match_reference) {
	test::Reference reference("chunks.txt");
	forEachReferenceChunk([&](int64_t seed, int level, int x, int y, const std::string& name) {
		auto* map = new ChunkManager();
		while (map->getChunkStage(x, y) < ChunkManager::CHUNK_STAGE_UNFINISHED_STAIRS) LevelGen::advanceChunk(map, x, y, level, seed);
		reference.check(name, hashChunk(map, x, y));
	});
}
