#include "minicraft/level/biome/ForestBiome.h"

#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/noise/LevelNoise.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

ForestBiome::ForestBiome() : Biome(-0.1f, (float)0, 0.5f) {}

void ForestBiome::generate(ChunkManager* map, int x, int y) {
	LevelNoise* noise = map->getTileNoise(x, y);

	double val = Math::abs(noise->getScale64Noise(x, y, 0) - noise->getScale64Noise(x, y, 1));

	/*if(val < 0.1)
	map.setTile(x, y, Tiles.get("water"), 0);
	else*/
	if (noise->getTileNoise(x, y, 0) < 0.6) {
		map->setTile(x, y, Tiles::get(u"tree"_s), 0);
	} else {
		map->setTile(x, y, Tiles::get(u"grass"_s), 0);
	}
}

} // namespace minicraft
