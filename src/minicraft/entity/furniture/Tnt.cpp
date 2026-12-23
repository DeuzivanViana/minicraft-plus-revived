#include "minicraft/entity/furniture/Tnt.h"

#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/ExplosionTileTicker.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/PowerGloveItem.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/screen/AchievementsDisplay.h"

namespace minicraft {

int Tnt::FUSE_TIME = 90;
int Tnt::BLAST_RADIUS = 32;
int Tnt::BLAST_DAMAGE = 75;

Tnt::Tnt()
	: Furniture(u"Tnt"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"tnt"_s),
		  new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"tnt"_s), 3, 2) {
	fuseLit = false;
	ftik = 0;
}

void Tnt::tick() {
	Furniture::tick();

	if (fuseLit) {
		ftik++;

		if (ftik >= FUSE_TIME) {
			// Blow up
			List<Entity*>* entitiesInRange =
				level->getEntitiesInRect(new Rectangle(x, y, BLAST_RADIUS * 2, BLAST_RADIUS * 2, Rectangle::CENTER_DIMS));

			for (Entity* e : *entitiesInRange) {
				float dist = (float)Math::hypot(e->x - x, e->y - y);
				int dmg = toInt(BLAST_DAMAGE * (1 - (dist / BLAST_RADIUS))) + 1;
				if (instanceOf<Mob>(e) && dmg > 0) {
					cast<Mob>(e)->onExploded(this, dmg);
				}

				// Ignite other bombs in range.
				if (instanceOf<Tnt>(e)) {
					Tnt* tnt = cast<Tnt>(e);
					if (!tnt->fuseLit) {
						tnt->fuseLit = true;
						Sound::play(u"fuse"_s);
						tnt->ftik = FUSE_TIME * 2 / 3;
					}
				}
			}

			int xt = x >> 4;
			int yt = (y - 2) >> 4;

			// Get the tiles that have been exploded.
			Array<Tile*> affectedTiles = level->getAreaTiles(xt, yt, 1);

			// Call the onExplode() event.
			for (int i = 0; i < affectedTiles.length; i++) {
				// This assumes that range is 1.
				affectedTiles[i]->onExplode(level, xt + i % 3 - 1, yt + i / 3 - 1);
			}

			AchievementsDisplay::setAchievement(u"minicraft.achievement.demolition"_s, true);
			Sound::play(u"explode"_s);
			ExplosionTileTicker::addTicker(level, xt, yt, 1);
			Furniture::remove();
		}
	}
}

void Tnt::render(Screen* screen) {
	if (fuseLit) {
		int colFctr = 100 * ((ftik % 15) / 5) + 200;
		col = Color::get(-1, colFctr, colFctr + 100, 555);
	}
	Furniture::render(screen);
}

bool Tnt::interact(Player* player, Item* heldItem, Direction* attackDir) {
	if (instanceOf<PowerGloveItem>(heldItem)) {
		if (!fuseLit) {
			return Furniture::interact(player, heldItem, attackDir);
		}
	} else {
		if (!fuseLit) {
			fuseLit = true;
			Sound::play(u"fuse"_s);
			return true;
		}
	}

	return false;
}

} // namespace minicraft
