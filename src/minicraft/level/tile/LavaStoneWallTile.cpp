#include "minicraft/level/tile/LavaStoneWallTile.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/particle/SmashParticle.h"
#include "minicraft/entity/particle/TextParticle.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

SpriteAnimation* LavaStoneWallTile::sprite = nullptr;

void LavaStoneWallTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	sprite = (new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"lava_stone_wall"_s))
				 ->setConnectionChecker(lambda<SpriteAnimation::TileConnectionChecker>(
					 [=](Level* level, int x, int y, Tile* tile, bool side) -> bool { return instanceOf<LavaStoneWallTile>(tile); }));
}

LavaStoneWallTile::LavaStoneWallTile() : Tile(u"Lava Stone Wall"_s, sprite) {}

bool LavaStoneWallTile::mayPass(Level* level, int x, int y, Entity* e) {
	return false;
}

void LavaStoneWallTile::hurt(Level* level, int x, int y, int dmg) {
	int damage = level->getData(x, y) + dmg;
	int sbwHealth = 100;
	if (Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		dmg = damage = sbwHealth;
	}

	level->add(new SmashParticle(x << 4, y << 4));
	Sound::play(u"monsterhurt"_s);

	level->add(new TextParticle(u""_s + dmg, (x << 4) + 8, (y << 4) + 8, Color::RED));
	if (damage >= sbwHealth) {
		level->dropItem((x << 4) + 8, (y << 4) + 8, 1, 3, Array<Item*> {Items::get(u"Lava Stone"_s)});
		level->setTile(x, y, Tiles::get(u"Lava Stone"_s));
	} else {
		level->setData(x, y, damage);
	}
}

bool LavaStoneWallTile::tick(Level* level, int xt, int yt) {
	int damage = level->getData(xt, yt);
	if (damage > 0) {
		level->setData(xt, yt, damage - 1);
		return true;
	}
	return false;
}

String LavaStoneWallTile::getName(int data) {
	return u"Lava Stone Wall"_s;
}

} // namespace minicraft
