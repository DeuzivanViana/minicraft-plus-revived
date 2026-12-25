#include "minicraft/level/tile/MissingTile.h"

#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/ChunkGenerator.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

MissingTile::MissingTile(String name) : Tile(name, new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"missing_tile"_s)) {}

bool MissingTile::mayPass(Level* level, int x, int y, Entity* e) {
	return false;
}

static int count = 0;

void MissingTile::forgetAll() {
	count = 0;
}

Tile* MissingTile::get(String name) {
	if (!Tiles::contains(name)) {
		if (count >= MAX_COUNT) {
			throw new RuntimeException(u"The world has too many tiles of missing mods"_s);
		}
		ChunkGenerator::waitUntilIdle(); // Its threads read the list of tiles.
		Tiles::add(new MissingTile(name));
		count++;
	}
	return Tiles::get(name);
}

} // namespace minicraft
