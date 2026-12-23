#include "minicraft/level/biome/RockBiome.h"

#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/noise/LevelNoise.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

RockBiome::RockBiome() : Biome((float)0, 1.2f, (float)0, 0.6f) {}

void RockBiome::generate(ChunkManager* map, int x, int y) {
	LevelNoise* noise = map->getTileNoise(x, y);
	if (noise->getHeight(x, y) > 0.35 && LevelGen::tileRandom(x, y)->nextDouble() < 0.002) {
		map->setTile(x, y, Tiles::get(u"Stairs Down"_s), 0);
	} else {
		map->setTile(x, y, Tiles::get(u"rock"_s), 0);
	}
}

float RockBiome::getGenerationWeight(LevelNoise* noise, int x, int y) {
	float a = (float)noise->getHeight(x, y) * 3.0f - 1.0f;
	return a * a * a * a * a * a * a * a * a * a * a * a * a;
}

} // namespace minicraft
