#include "minicraft/level/tile/farming/PotatoTile.h"

#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

PotatoTile::PotatoTile(String name) : CropTile(name, nullptr) {
	spritStages = Array<SpriteLinker::LinkedSprite*> {new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"potato_stage0"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"potato_stage1"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"potato_stage2"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"potato_stage3"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"potato_stage4"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"potato_stage5"_s)};
}

void PotatoTile::render(Screen* screen, Level* level, int x, int y) {
	int age = (level->getData(x, y) >> 3) & maxAge;
	Tiles::get(u"Farmland"_s)->render(screen, level, x, y);
	int stage = toInt((float)age / maxAge * 5);
	screen->render(x << 4, y << 4, spritStages[stage]);
}

} // namespace minicraft
