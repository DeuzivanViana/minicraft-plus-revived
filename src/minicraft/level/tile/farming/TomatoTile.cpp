#include "minicraft/level/tile/farming/TomatoTile.h"

#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

TomatoTile::TomatoTile(String name) : CropTile(name, u"tomato seeds"_s) {
	spritStages = Array<SpriteLinker::LinkedSprite*> {new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"tomato_stage0"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"tomato_stage1"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"tomato_stage2"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"tomato_stage3"_s)};
}

void TomatoTile::render(Screen* screen, Level* level, int x, int y) {
	int age = (level->getData(x, y) >> 3) & maxAge;
	Tiles::get(u"Farmland"_s)->render(screen, level, x, y);
	int stage = toInt((float)age / maxAge * 3);
	screen->render(x * 16, y * 16, spritStages[stage]);
}

} // namespace minicraft
