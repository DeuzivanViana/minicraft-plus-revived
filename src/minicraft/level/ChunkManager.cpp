#include "minicraft/level/ChunkManager.h"

#include "minicraft/gfx/Point.h"
#include "minicraft/level/noise/LevelNoise.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

ChunkManager::ChunkManager() {
	chunks = new HashMap<Integer, Map<Integer, ChunkManager::Chunk*>*>();
}

Set<Point*>* ChunkManager::getAllChunks() {
	HashSet<Point*>* out = new HashSet<Point*>();
	for (int x : *chunks->keySet()) {
		for (int y : *chunks->get(Integer(x))->keySet()) {
			out->add(new Point(x, y));
		}
	}
	return out;
}

ChunkManager::Chunk* ChunkManager::getChunk(int cX, int cY) {
	ChunkManager::Chunk* last = lastChunk;
	if (last != nullptr && last->x == cX && last->y == cY) {
		return last;
	}
	// If [cX][cY] are not keys in chunks, put them there
	if (!chunks->containsKey(Integer(cX))) {
		chunks->put(Integer(cX), new HashMap<Integer, ChunkManager::Chunk*>());
	}
	if (!chunks->get(Integer(cX))->containsKey(Integer(cY))) {
		chunks->get(Integer(cX))->put(Integer(cY), new ChunkManager::Chunk(cX, cY));
	}
	return lastChunk = chunks->get(Integer(cX))->get(Integer(cY));
}

void ChunkManager::publishChunk(ChunkManager::Chunk* chunk) {
	ChunkManager::Chunk* previous = getChunk(chunk->x, chunk->y);
	previous->requested = false;
	if (previous->stage >= CHUNK_STAGE_UNFINISHED_STAIRS) {
		return;
	}
	chunks->get(Integer(chunk->x))->put(Integer(chunk->y), chunk);
	lastChunk = chunk;
}

/** Returns the position of a tile in the arrays of its chunk. */
static int tileIndex(int x, int y) {
	return Math::floorMod(x, ChunkManager::CHUNK_SIZE) + Math::floorMod(y, ChunkManager::CHUNK_SIZE) * ChunkManager::CHUNK_SIZE;
}

ChunkManager::Chunk* ChunkManager::getTileChunk(int tileX, int tileY) {
	int cX = Math::floorDiv(tileX, CHUNK_SIZE);
	int cY = Math::floorDiv(tileY, CHUNK_SIZE);
	return getChunk(cX, cY);
}

Tile* ChunkManager::getTile(int x, int y) {
	return Tiles::get(getTileChunk(x, y)->ids[tileIndex(x, y)]);
}

void ChunkManager::setTile(int x, int y, Tile* t, int dataVal) {
	ChunkManager::Chunk* chunk = getTileChunk(x, y);
	int index = tileIndex(x, y);
	chunk->ids[index] = t->id;
	chunk->data[index] = (int16_t)dataVal;
	chunk->changed = true;
}

int ChunkManager::getData(int x, int y) {
	return getTileChunk(x, y)->data[tileIndex(x, y)];
}

void ChunkManager::setData(int x, int y, int val) {
	ChunkManager::Chunk* chunk = getTileChunk(x, y);
	int index = tileIndex(x, y);
	if (chunk->data[index] != (int16_t)val) {
		chunk->data[index] = (int16_t)val;
		chunk->changed = true;
	}
}

int ChunkManager::getChunkStage(int chunkX, int chunkY) {
	// If [cX][cY] are not keys in chunks, stage must be 0
	if (!chunks->containsKey(Integer(chunkX)) || !chunks->get(Integer(chunkX))->containsKey(Integer(chunkY))) {
		return CHUNK_STAGE_NONE;
	}
	return chunks->get(Integer(chunkX))->get(Integer(chunkY))->stage;
}

LevelNoise* ChunkManager::getChunkNoise(int chunkX, int chunkY) {
	return getChunk(chunkX, chunkY)->noise;
}

LevelNoise* ChunkManager::getTileNoise(int x, int y) {
	return getTileChunk(x, y)->noise;
}

void ChunkManager::setChunkStage(int chunkX, int chunkY, int stage) {
	ChunkManager::Chunk* chunk = getChunk(chunkX, chunkY);
	chunk->stage = (int16_t)stage;

	// Let go of noise if no longer needed
	if (stage == CHUNK_STAGE_UNFINISHED_STAIRS) {
		chunk->noise = nullptr;
	}
}

void ChunkManager::setChunkNoise(int chunkX, int chunkY, LevelNoise* noise) {
	getChunk(chunkX, chunkY)->noise = noise;
}

ChunkManager::Chunk::Chunk(int x, int y) : x(x), y(y) {
	ids = newArray<int16_t>(CHUNK_SIZE * CHUNK_SIZE);
	data = newArray<int16_t>(CHUNK_SIZE * CHUNK_SIZE);
}

} // namespace minicraft
