#include "minicraft/level/biome/DesertBiome.h"

#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/noise/LevelNoise.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

DesertBiome::DesertBiome() : Biome(0.3f, (float)0, -0.6f) {}

void DesertBiome::generate(ChunkManager* map, int x, int y) {
	LevelNoise* noise = map->getTileNoise(x, y);
	double val = Math::abs(noise->getScale64Noise(x, y, 0) - noise->getScale64Noise(x, y, 1));
	double mval = Math::abs(Math::abs(noise->getScale16Noise(x, y, 0) - noise->getScale16Noise(x, y, 1)) - noise->getScale16Noise(x, y, 2));

	/*if(val < 0.07)
	map.setTile(x, y, Tiles.get("water"), 0);
	else*/
	if (val > 0.5 && mval < 0.5) {
		map->setTile(x, y, Tiles::get(u"rock"_s), 0);

		if (val > 0.65 && mval < 0.35 && LevelGen::tileRandom(x, y)->nextDouble() < 0.005) {
			map->setTile(x, y, Tiles::get(u"Stairs Down"_s), 0);
		}
	} else if (noise->getScale8Noise(x, y, 0) < -0.25 && noise->getTileNoise(x, y, 1) < -0.4) {
		map->setTile(x, y, Tiles::get(u"cactus"_s), 0);
	} else {
		map->setTile(x, y, Tiles::get(u"sand"_s), 0);
	}
}

} // namespace minicraft
