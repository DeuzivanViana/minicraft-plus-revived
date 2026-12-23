#pragma once

#include "minicraft/level/ChunkManager.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Simplex;

class LevelGen : public Object {
	static int64_t worldSeed;
	static Random* random;
	static Simplex* noise;

public:
	Array<double> values; // An array of doubles, used to help making noise for the map

private:
	int w = 0; // Width and height of the map
	int h = 0; // Width and height of the map
	static constexpr int stairRadius = 15;
	static constexpr int NOISE_LAYER_DIFF = 100;

public:
	static constexpr int SKY_LEVEL = 1;
	static constexpr int SURFACE_LEVEL = 0;
	static constexpr int IRON_LEVEL = -1;
	static constexpr int GOLD_LEVEL = -2;
	static constexpr int GEM_LEVEL = -3;
	static constexpr int DUNGEON_LEVEL = -4;

	/**
	 * This creates noise to create random values for level generation
	 */
	LevelGen(int w, int h, int featureSize);
	LevelGen(int w, int h, int featureSize, int layer);
	LevelGen(int xOffset, int yOffset, int w, int h, int featureSize);
	LevelGen(int xOffset, int yOffset, int w, int h, int featureSize, int layer);

private:
	double sample(int x, int y);
	void setSample(int x, int y, double value);

public:
	static void generateChunk(ChunkManager* chunkManager, int x, int y, int level, int64_t seed);
	static ChunkManager* createAndValidateMap(int w, int h, int level, int64_t seed);

private:
	static void generateTopChunk(ChunkManager* map, int chunkX, int chunkY);
	static void generateDungeonChunk(ChunkManager* map, int chunkX, int chunkY);
	static void generateUndergroundChunk(ChunkManager* map, int chunkX, int chunkY, int depth);
	static void generateSkyChunk(ChunkManager* map, int chunkX, int chunkY);

public:
	/** When set, `tileRandom` depends only on this value and the tile, which makes the generated chunks repeatable. */
	static Long fixedTileSeed;
	/** Returns the random numbers for the rare tiles of a biome, such as stairs. Like in the original, they do not depend on the world seed. */
	static Random* tileRandom(int x, int y);

	/**
	 * Generates a chunk of the endless world, up to the stage in which only the links to the other levels are missing.
	 * It uses nothing of the world, so any thread can call it.
	 */
	static ChunkManager::Chunk* createChunk(int x, int y, int level, int64_t seed);

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
