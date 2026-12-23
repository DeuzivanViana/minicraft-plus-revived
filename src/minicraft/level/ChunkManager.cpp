#include "minicraft/level/ChunkManager.h"

#include "minicraft/gfx/Point.h"
#include "minicraft/level/biome/Biome.h"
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
	// If [cX][cY] are not keys in chunks, put them there
	if (!chunks->containsKey(Integer(cX))) {
		chunks->put(Integer(cX), new HashMap<Integer, ChunkManager::Chunk*>());
	}
	if (!chunks->get(Integer(cX))->containsKey(Integer(cY))) {
		chunks->get(Integer(cX))->put(Integer(cY), new ChunkManager::Chunk());
	}
	return chunks->get(Integer(cX))->get(Integer(cY));
}

ChunkManager::Chunk* ChunkManager::getTileChunk(int tileX, int tileY) {
	int cX = Math::floorDiv(tileX, CHUNK_SIZE);
	int cY = Math::floorDiv(tileY, CHUNK_SIZE);
	return getChunk(cX, cY);
}

Tile* ChunkManager::getTile(int x, int y) {
	return Tiles::get(getTileChunk(x, y)->getTileDat(x, y)->id);
}

void ChunkManager::setTile(int x, int y, Tile* t, int dataVal) {
	ChunkManager::TileDat* dat = getTileChunk(x, y)->getTileDat(x, y);
	dat->id = t->id;
	dat->data = (int16_t)dataVal;
}

int ChunkManager::getData(int x, int y) {
	return getTileChunk(x, y)->getTileDat(x, y)->data;
}

Biome* ChunkManager::getBiome(int x, int y) {
	return getTileChunk(x, y)->getTileDat(x, y)->getBiome();
}

Biome* ChunkManager::setBiome(int x, int y, Biome* b) {
	return getTileChunk(x, y)->getTileDat(x, y)->biome = b;
}

void ChunkManager::setData(int x, int y, int val) {
	getTileChunk(x, y)->getTileDat(x, y)->data = (int16_t)val;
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
	getChunk(chunkX, chunkY)->stage = (int16_t)stage;

	// Let go of noise if no longer needed
	if (stage == CHUNK_STAGE_UNFINISHED_STAIRS) {
		chunks->get(Integer(chunkX))->get(Integer(chunkY))->noise = nullptr;
	}
}

void ChunkManager::setChunkNoise(int chunkX, int chunkY, LevelNoise* noise) {
	getChunk(chunkX, chunkY)->noise = noise;
}

ChunkManager::Chunk::Chunk() {
	tiles = newArray<ChunkManager::TileDat*>(CHUNK_SIZE * CHUNK_SIZE);
}

ChunkManager::TileDat* ChunkManager::Chunk::getTileDat(int tileX, int tileY) {
	int index = Math::floorMod(tileX, CHUNK_SIZE) + Math::floorMod(tileY, CHUNK_SIZE) * CHUNK_SIZE;
	if (tiles[index] == nullptr) {
		tiles[index] = new ChunkManager::TileDat((int16_t)0);
	}
	return tiles[index];
}

ChunkManager::TileDat::TileDat(int16_t id) {
	this->id = id;
	this->data = 0;
}

Biome* ChunkManager::TileDat::getBiome() {
	return biome;
}

} // namespace minicraft
