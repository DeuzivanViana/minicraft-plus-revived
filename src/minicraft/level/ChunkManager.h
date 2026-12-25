#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class LevelNoise;
class Point;
class Tile;

class ChunkManager : public Object {
public:
	class Chunk;

	static constexpr int CHUNK_SIZE = 64;
	static constexpr int CHUNK_STAGE_NONE = 0;
	static constexpr int CHUNK_STAGE_UNFINISHED_STAIRS = 3;
	static constexpr int CHUNK_STAGE_DONE = 4;

	/**
	 * A data structure where
	 * [x][y] input points to CHUNK_SIZE x CHUNK_SIZE tiles
	 */
	Map<Integer, Map<Integer, ChunkManager::Chunk*>*>* chunks = nullptr;
	ChunkManager();
	Set<Point*>* getAllChunks();

private:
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
	void setData(int x, int y, int val);
	int getChunkStage(int chunkX, int chunkY);
	LevelNoise* getChunkNoise(int chunkX, int chunkY);
	LevelNoise* getTileNoise(int x, int y);
	void setChunkStage(int chunkX, int chunkY, int stage);
	void setChunkNoise(int chunkX, int chunkY, LevelNoise* noise);
	/** Puts a chunk that was generated apart in its place, unless the place already has a generated chunk. */
	void publishChunk(ChunkManager::Chunk* chunk);
	/** Returns the chunk, which is created empty if it does not exist. */
	ChunkManager::Chunk* getChunk(int cX, int cY);

	class Chunk : public Object {
	public:
		const int x;
		const int y;
		/** The tiles in rows: their ids and their data. */
		Array<int16_t> ids;
		Array<int16_t> data;
		/** Only used while the chunk is generated. */
		LevelNoise* noise = nullptr;
		/** What mods put on its tiles, until the chunk becomes a part of a level. Null if there is nothing. See `ModLand`. */
		ArrayList<Object*>* extras = nullptr;
		int16_t stage = 0;
		/** Whether the chunk is waiting for the generator. */
		bool requested = false;
		/** Whether a tile changed since the chunk was last saved. */
		bool changed = true;

		Chunk(int x, int y);
	};

private:
	/** The chunk that was used last. Neighboring tiles are often in the same chunk, which makes the search unnecessary. */
	ChunkManager::Chunk* lastChunk = nullptr;
};

} // namespace minicraft
