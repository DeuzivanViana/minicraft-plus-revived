#include "minicraft/level/biome/RiverBiome.h"

#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/noise/LevelNoise.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

RiverBiome::RiverBiome() : Biome((float)0, -0.1f, 0.1f, 0.4f) {}

void RiverBiome::generate(ChunkManager* map, int x, int y) {
	map->setTile(x, y, Tiles::get(u"water"_s), 0);
}

float RiverBiome::getGenerationWeight(LevelNoise* noise, int x, int y) {
	int l = noise->getLayers();
	return Math::min(0.5f / (float)Math::abs(noise->getScale128Noise(x, y, l - 1) - noise->getScale128Noise(x, y, l - 2)), 10.0f);
}

} // namespace minicraft
