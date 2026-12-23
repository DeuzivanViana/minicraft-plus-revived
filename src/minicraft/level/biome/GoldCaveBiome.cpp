#include "minicraft/level/biome/GoldCaveBiome.h"

#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/noise/LevelNoise.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

GoldCaveBiome::GoldCaveBiome() : Biome(0.3f, 0.1f, 0.3f) {}

void GoldCaveBiome::generate(ChunkManager* map, int x, int y) {
	LevelNoise* noise = map->getTileNoise(x, y);

	double val = Math::abs(noise->getScale16Noise(x, y, 0) - noise->getScale16Noise(x, y, 1));
	double mval = Math::abs(Math::abs(noise->getScale16Noise(x, y, 0) - noise->getScale16Noise(x, y, 1)) - noise->getScale16Noise(x, y, 2));
	double nval = Math::abs(Math::abs(noise->getScale16Noise(x, y, 3) - noise->getScale16Noise(x, y, 4)) - noise->getScale16Noise(x, y, 5));
	double wval = Math::abs(Math::abs(noise->getScale16Noise(x, y, 6) - noise->getScale16Noise(x, y, 7)) - noise->getScale16Noise(x, y, 8));
	if (val > 0.25 && wval < 0.45) {
		map->setTile(x, y, Tiles::get(u"water"_s), 0);
	} else if ((val > 0.125 && mval < 0.20) || nval < 0.25) {
		map->setTile(x, y, Tiles::get(u"dirt"_s), 0);
	} else if (noise->getScale16Noise(x, y, 9) > 0.675) {
		map->setTile(x, y, Tiles::get(u"gold Ore"_s), 0);
	} else if (noise->getScale32Noise(x, y, 3) > 0.825) {
		map->setTile(x, y, Tiles::get(u"Lapis"_s), 0);
	} else if (LevelGen::tileRandom(x, y)->nextDouble() < 0.0025) {
		map->setTile(x, y, Tiles::get(u"Stairs Down"_s), 0);
	} else {
		map->setTile(x, y, Tiles::get(u"rock"_s), 0);
	}
}

} // namespace minicraft
