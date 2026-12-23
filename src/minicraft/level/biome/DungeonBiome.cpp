#include "minicraft/level/biome/DungeonBiome.h"

#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/Structure.h"
#include "minicraft/level/noise/LevelNoise.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

DungeonBiome::DungeonBiome() : Biome((float)0, (float)0, (float)0) {}

void DungeonBiome::generate(ChunkManager* map, int x, int y) {
	LevelNoise* noise = map->getTileNoise(x, y);
	double val = Math::abs(noise->getScale16Noise(x, y, 0) - noise->getScale16Noise(x, y, 1));

	Random* r = LevelGen::tileRandom(x, y);

	bool generateDecor = r->nextDouble() < 0.001;

	if (val < 0.15) {
		map->setTile(x, y, Tiles::get(u"Obsidian Wall"_s), 0);
	} else if (val < 0.18) {
		map->setTile(x, y, Tiles::get(u"Lava"_s), 0);
	} else {
		generateDecor = false;
		int selection = toInt(Math::abs(noise->getScale16Noise(x, y, 2) * 9)) % 3;
		if (r->nextDouble() < 0.0001) {
			map->setTile(x, y, Tiles::get(u"Stairs Down"_s), 0);
		} else if (selection == 0) {
			map->setTile(x, y, Tiles::get(u"Obsidian"_s), 0);
		} else if (selection == 1) {
			map->setTile(x, y, Tiles::get(u"Raw Obsidian"_s), 0);
		} else {
			map->setTile(x, y, Tiles::get(u"dirt"_s), 0);
		}
	}

	if (generateDecor) {
		Structure::ornateLavaPool->draw(map, x, y);
	}
}

} // namespace minicraft
