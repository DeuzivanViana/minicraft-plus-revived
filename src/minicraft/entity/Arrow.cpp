#include "minicraft/entity/Arrow.h"

#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

Arrow::Arrow(Mob* owner, Direction* dir, int dmg) : Arrow(owner, owner->x, owner->y, dir, dmg) {}

Arrow::Arrow(Mob* owner, int x, int y, Direction* dir, int dmg) : Entity(Math::abs(dir->getX()) + 1, Math::abs(dir->getY()) + 1) {
	sprite = (new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"arrow"_s))->setSpriteSize(1, 1);
	this->owner = owner;
	this->x = x;
	this->y = y;
	this->dir = dir;

	damage = dmg;
	col = Color::get(-1, 111, 222, 430);

	int xt = 0;
	if (dir == Direction::LEFT) {
		xt = 1;
	}
	if (dir == Direction::UP) {
		xt = 2;
	}
	if (dir == Direction::DOWN) {
		xt = 3;
	}
	sprite->setSpritePos(xt, 0);

	if (damage > 3) {
		speed = 8;
	} else if (damage >= 0) {
		speed = 7;
	} else {
		speed = 6;
	}
}

String Arrow::getData() {
	return owner->eid + u":"_s + dir->ordinal() + u":"_s + damage;
}

void Arrow::tick() {
	if (x < 0 || x >> 4 > level->w || y < 0 || y >> 4 > level->h) {
		remove(); // Remove when out of bounds
		return;
	}

	x += dir->getX() * speed;
	y += dir->getY() * speed;

	// TODO I think I can just use the xr yr vars, and the normal system with touchedBy(entity) to detect collisions instead.

	List<Entity*>* entitylist = level->getEntitiesInRect(new Rectangle(x, y, 0, 0, Rectangle::CENTER_DIMS));
	bool criticalHit = random->nextInt(11) < 9;
	for (Entity* hit : *entitylist) {
		if (instanceOf<Mob>(hit) && hit != owner && !(instanceOf<Player>(hit) && instanceOf<Player>(owner))) { // Players are on the same side.
			Mob* mob = cast<Mob>(hit);
			damage += (instanceOf<Player>(hit) ? 0 : 3) + (criticalHit ? 0 : 1); // Extra damage bonus.
			damage = mob->calculateEntityDamage(this, damage);
			mob->hurt(owner, damage, dir); //normal hurting to other mobs
		}

		if (!level->getTile(x >> 4, y >> 4)->mayPass(level, x >> 4, y >> 4, this)
			&& !level->getTile(x >> 4, y >> 4)->connectsToFluid(level, x >> 4, y >> 4) && level->getTile(x >> 4, y >> 4)->id != 16) {
			this->remove();
			try {
				sprite->destroy();
			} catch (DestroyFailedException* e) {
				(void)e;
				Logging::SPRITE->trace(e);
			}
		}
	}
}

bool Arrow::isSolid() {
	return false;
}

void Arrow::render(Screen* screen) {
	screen->render(x - 4, y - 4, sprite);
}

} // namespace minicraft
