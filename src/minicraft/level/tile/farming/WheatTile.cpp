#include "minicraft/level/tile/farming/WheatTile.h"

#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

WheatTile::WheatTile(String name) : CropTile(name, u"wheat seeds"_s) {
	spritStages = Array<SpriteLinker::LinkedSprite*> {new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"wheat_stage0"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"wheat_stage1"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"wheat_stage2"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"wheat_stage3"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"wheat_stage4"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"wheat_stage5"_s)};
}

void WheatTile::render(Screen* screen, Level* level, int x, int y) {
	int age = (level->getData(x, y) >> 3) & maxAge;
	Tiles::get(u"Farmland"_s)->render(screen, level, x, y);
	int stage = toInt((float)age / maxAge * 5);
	screen->render(x << 4, y << 4, spritStages[stage]);
}

} // namespace minicraft
