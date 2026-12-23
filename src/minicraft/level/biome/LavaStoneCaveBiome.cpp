#include "minicraft/level/biome/LavaStoneCaveBiome.h"

#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/noise/LevelNoise.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

LavaStoneCaveBiome::LavaStoneCaveBiome() : Biome(0.3f, (float)0, 0.6f) {}

void LavaStoneCaveBiome::generate(ChunkManager* map, int x, int y) {
	LevelNoise* noise = map->getTileNoise(x, y);

	double val = Math::abs(noise->getScale16Noise(x, y, 0) - noise->getScale32Noise(x, y, 1));
	double mval = Math::abs(Math::abs(noise->getScale16Noise(x, y, 0) - noise->getScale16Noise(x, y, 1)) - noise->getScale16Noise(x, y, 2));
	double nval = Math::abs(Math::abs(noise->getScale16Noise(x, y, 3) - noise->getScale16Noise(x, y, 4)) - noise->getScale16Noise(x, y, 5));
	double wval = Math::abs(Math::abs(noise->getScale16Noise(x, y, 6) - noise->getScale16Noise(x, y, 7)) - noise->getScale16Noise(x, y, 8));
	if (val > 0.25 && wval < 0.45) {
		map->setTile(x, y, Tiles::get(u"lava"_s), 0);
	} else if ((val > 0.125 && mval < 0.20) || nval < 0.25) {
		map->setTile(x, y, Tiles::get(u"Ashed Dirt"_s), 0);
	} else if (noise->getScale16Noise(x, y, 9) > 0.7) {
		map->setTile(x, y, Tiles::get(u"gem Ore"_s), 0);
	} else if (noise->getScale32Noise(x, y, 3) > 0.85) {
		map->setTile(x, y, Tiles::get(u"Lava Stone"_s), 0);
	} else if (LevelGen::tileRandom(x, y)->nextDouble() < 0.002) {
		map->setTile(x, y, Tiles::get(u"Stairs Down"_s), 0);
	} else {
		map->setTile(x, y, Tiles::get(u"hard rock"_s), 0);
	}
}

} // namespace minicraft
