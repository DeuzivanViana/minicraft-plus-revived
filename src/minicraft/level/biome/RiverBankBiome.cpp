#include "minicraft/level/biome/RiverBankBiome.h"

#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/noise/LevelNoise.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

RiverBankBiome::RiverBankBiome() : Biome((float)0, -0.1f, 0.1f, 0.3f) {}

void RiverBankBiome::generate(ChunkManager* map, int x, int y) {
	map->setTile(x, y, Tiles::get(u"sand"_s), 0);
}

float RiverBankBiome::getGenerationWeight(LevelNoise* noise, int x, int y) {
	int l = noise->getLayers();
	return Math::min(0.55f / (float)Math::abs(noise->getScale128Noise(x, y, l - 1) - noise->getScale128Noise(x, y, l - 2)), 3.0f);
}

} // namespace minicraft
