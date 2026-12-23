#include "minicraft/level/biome/SurfaceBiome.h"

#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/noise/LevelNoise.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

SurfaceBiome::SurfaceBiome() : Biome(-0.25f, (float)0, 0.3f) {}

void SurfaceBiome::generate(ChunkManager* map, int x, int y) {
	LevelNoise* noise = map->getTileNoise(x, y);

	double val = Math::abs(noise->getScale64Noise(x, y, 0) - noise->getScale64Noise(x, y, 1));
	double mval = Math::abs(Math::abs(noise->getScale16Noise(x, y, 0) - noise->getScale16Noise(x, y, 1)) - noise->getScale16Noise(x, y, 2));

	if (val > 0.75 && mval < 0.35) {
		map->setTile(x, y, Tiles::get(u"rock"_s), 0);

		if (val > 0.85 && mval < 0.25 && LevelGen::tileRandom(x, y)->nextDouble() < 0.005) {
			map->setTile(x, y, Tiles::get(u"Stairs Down"_s), 0);
		}
	} else if (noise->getScale16Noise(x, y, 2) < -0.6 && noise->getTileNoise(x, y, 0) < 0.4) {
		map->setTile(x, y, Tiles::get(u"tree"_s), 0);
	} else if (noise->getScale32Noise(x, y, 2) + noise->getScale8Noise(x, y, 0) < -0.6 && noise->getTileNoise(x, y, 1) < -0.4) {
		map->setTile(x, y, Tiles::get(u"flower"_s), toInt(Math::abs(noise->getScale8Noise(x, y, 1) * 24)) % 12);
	} else {
		map->setTile(x, y, Tiles::get(u"grass"_s), 0);
	}
}

} // namespace minicraft
