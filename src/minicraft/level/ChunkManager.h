#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Biome;
class LevelNoise;
class Point;
class Tile;

class ChunkManager : public Object {
public:
	class Chunk;
	class TileDat;

	static constexpr int CHUNK_SIZE = 64;
	static constexpr int CHUNK_STAGE_NONE = 0;
	static constexpr int CHUNK_STAGE_PRIMED_NOISE = 1;
	static constexpr int CHUNK_STAGE_ASSIGNED_BIOMES = 2;
	static constexpr int CHUNK_STAGE_UNFINISHED_STAIRS = 3;
	static constexpr int CHUNK_STAGE_DONE = 4;

	/**
	 * A data structure where
	 * [x][y] input points to CHUNK_SIZE x CHUNK_SIZE list of TileDat
	 */
	Map<Integer, Map<Integer, ChunkManager::Chunk*>*>* chunks = nullptr;
	ChunkManager();
	Set<Point*>* getAllChunks();

private:
	ChunkManager::Chunk* getChunk(int cX, int cY);

	/**
	 * Return the chunk  in which the tileX and tileY land
	 */
	ChunkManager::Chunk* getTileChunk(int tileX, int tileY);

public:
	/**
	 * Returns a tile. After finding the right chunk, mods x and y to the range 0-CHUNK_SIZE as to never be out of bounds
	 */
	Tile* getTile(int x, int y);

	/**
	 * Updates a tile. After finding the right chunk, mods x and y to the range 0-CHUNK_SIZE as to never be out of bounds
	 */
	void setTile(int x, int y, Tile* t, int dataVal);
	int getData(int x, int y);
	Biome* getBiome(int x, int y);
	Biome* setBiome(int x, int y, Biome* b);
	void setData(int x, int y, int val);
	int getChunkStage(int chunkX, int chunkY);
	LevelNoise* getChunkNoise(int chunkX, int chunkY);
	LevelNoise* getTileNoise(int x, int y);
	void setChunkStage(int chunkX, int chunkY, int stage);
	void setChunkNoise(int chunkX, int chunkY, LevelNoise* noise);
	class Chunk : public Object {
	protected:
		Array<ChunkManager::TileDat*> tiles;

	public:
		int16_t stage = 0;
		LevelNoise* noise = nullptr;
		Chunk();
		ChunkManager::TileDat* getTileDat(int tileX, int tileY);
	};

	class TileDat : public Object {
	public:
		Biome* biome = nullptr;
		int16_t id = 0;
		int16_t data = 0;
		explicit TileDat(int16_t id);
		Biome* getBiome();
	};
};

} // namespace minicraft
