#include "minicraft/level/biome/SkyBiome.h"

#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/noise/LevelNoise.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

SkyBiome::SkyBiome() : Biome((float)0, (float)0, (float)0) {}

void SkyBiome::generate(ChunkManager* map, int x, int y) {
	LevelNoise* noise = map->getTileNoise(x, y);
	double val = Math::abs(noise->getScale8Noise(x, y, 0) - noise->getScale8Noise(x, y, 1));

	if (val < 0.15) {
		map->setTile(x, y, Tiles::get(u"Infinite Fall"_s), 0);
	} else if (noise->getScale8Noise(x, y, 3) < -0.65) {
		map->setTile(x, y, Tiles::get(u"Cloud Cactus"_s), 0);
	} else if (LevelGen::tileRandom(x, y)->nextDouble() < 0.0001 * 5) {
		map->setTile(x, y, Tiles::get(u"Stairs Down"_s), 0);
	} else {
		map->setTile(x, y, Tiles::get(u"cloud"_s), 0);
	}
}

} // namespace minicraft
