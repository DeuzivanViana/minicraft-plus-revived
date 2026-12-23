#include "minicraft/level/biome/OceanBiome.h"

#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/noise/LevelNoise.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

OceanBiome::OceanBiome() : Biome((float)0, -1.0f, 0.2f) {}

void OceanBiome::generate(ChunkManager* map, int x, int y) {
	map->setTile(x, y, Tiles::get(u"water"_s), 0);
}

float OceanBiome::getGenerationWeight(LevelNoise* noise, int x, int y) {
	return (float)Math::pow(-noise->getHeight(x, y) * 4, 5);
}

} // namespace minicraft
