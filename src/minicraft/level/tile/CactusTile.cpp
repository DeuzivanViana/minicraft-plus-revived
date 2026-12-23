#include "minicraft/level/tile/CactusTile.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/particle/SmashParticle.h"
#include "minicraft/entity/particle/TextParticle.h"
#include "minicraft/entity/vehicle/Boat.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

SpriteAnimation* CactusTile::sprite = nullptr;

void CactusTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	sprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"cactus"_s);
}

CactusTile::CactusTile(String name) : Tile(name, sprite) {}

bool CactusTile::connectsToSand(Level* level, int x, int y) {
	return true;
}

bool CactusTile::mayPass(Level* level, int x, int y, Entity* e) {
	return false;
}

bool CactusTile::hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) {
	int damage = level->getData(x, y) + dmg;
	int cHealth = 10;
	if (Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		dmg = damage = cHealth;
	}
	level->add(new SmashParticle(x << 4, y << 4));
	level->add(new TextParticle(u""_s + dmg, (x << 4) + 8, (y << 4) + 8, Color::RED));

	if (damage >= cHealth) {
		//int count = random.nextInt(2) + 2;
		level->setTile(x, y, Tiles::get(u"sand"_s));
		Sound::play(u"monsterhurt"_s);
		level->dropItem((x << 4) + 8, (y << 4) + 8, 2, 4, Array<Item*> {Items::get(u"Cactus"_s)});
	} else {
		level->setData(x, y, damage);
	}
	return true;
}

void CactusTile::render(Screen* screen, Level* level, int x, int y) {
	Tiles::get(u"Sand"_s)->render(screen, level, x, y);
	sprite->render(screen, level, x, y);
}

void CactusTile::bumpedInto(Level* level, int x, int y, Entity* entity) {
	if (instanceOf<Boat>(entity)) {
		cast<Boat>(entity)->hurt();
	}
	if (!(instanceOf<Mob>(entity))) {
		return;
	}
	Mob* m = cast<Mob>(entity);
	if (Settings::get(u"diff"_s)->equals(box(u"minicraft.settings.difficulty.easy"_s))) {
		m->hurt(this, x, y, 1);
	}
	if (Settings::get(u"diff"_s)->equals(box(u"minicraft.settings.difficulty.normal"_s))) {
		m->hurt(this, x, y, 1);
	}
	if (Settings::get(u"diff"_s)->equals(box(u"minicraft.settings.difficulty.hard"_s))) {
		m->hurt(this, x, y, 2);
	}
}

bool CactusTile::tick(Level* level, int xt, int yt) {
	int damage = level->getData(xt, yt);
	if (damage > 0) {
		level->setData(xt, yt, damage - 1);
		return true;
	}
	return false;
}

} // namespace minicraft
