#include "minicraft/mod/ModProjectile.h"

#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"

namespace minicraft {

ModProjectile::ModProjectile(Kind* kind, Mob* owner, double speedX, double speedY)
	: Entity(2, 2), kind(kind), owner(owner), exactX(owner->x), exactY(owner->y), speedX(speedX), speedY(speedY) {
	x = owner->x;
	y = owner->y;
}

void ModProjectile::tick() {
	if (++age > kind->lifetime) {
		remove();
		return;
	}
	int steps = toInt(Math::max(Math::abs(speedX), Math::abs(speedY)) / 4) + 1; // Fast ones must not jump over a wall or a creature.
	for (int i = 0; i < steps; i++) {
		exactX += speedX / steps;
		exactY += speedY / steps;
		x = toInt(Math::floor(exactX));
		y = toInt(Math::floor(exactY));
		bool blocked = !level->isGenerated(x >> 4, y >> 4) || (!kind->throughWalls && !level->getTile(x >> 4, y >> 4)->mayPass(level, x >> 4, y >> 4, this));
		if (blocked || hit()) {
			remove();
			return;
		}
	}
}

bool ModProjectile::hit() {
	for (Entity* entity : *level->getEntitiesInRect(new Rectangle(x, y, 4, 4, Rectangle::CENTER_DIMS))) {
		if (instanceOf<Mob>(entity) && !entity->isRemoved() && instanceOf<Player>(entity) != instanceOf<Player>(owner)) {
			cast<Mob>(entity)->hurt(owner, kind->damage, Direction::getDirection(toInt(speedX * 100), toInt(speedY * 100)));
			return true;
		}
	}
	return false;
}

void ModProjectile::render(Screen* screen) {
	screen->render(x - 4, y - 4, kind->sprite);
}

} // namespace minicraft
