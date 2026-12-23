#include "minicraft/entity/vehicle/Boat.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/LavaTile.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/level/tile/WaterTile.h"
#include "minicraft/util/Vector2.h"

namespace minicraft {

Array<Array<SpriteLinker::LinkedSprite*>> Boat::boatSprites;

void Boat::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();

	boatSprites = Array<Array<SpriteLinker::LinkedSprite*>> {
		Mob::compileSpriteList(0, 0, 3, 3, 0, 4, u"boat"_s), Mob::compileSpriteList(0, 3, 3, 3, 0, 4, u"boat"_s)};
}

Boat::Boat(Direction* dir) : Entity(6, 6) {
	this->dir = dir;
}

void Boat::render(Screen* screen) {
	int xo = x - 8; // Horizontal
	int yo = y - 8; // Vertical

	switch (dir->ordinal()) {
		case Direction::ORD_UP:
			// if currently riding upwards...
			screen->render(xo - 4, yo - 4, boatSprites[0][((walkDist >> 3) & 1) + 2]->getSprite());
			break;
		case Direction::ORD_LEFT:
			// Riding to the left... (Same as above)
			screen->render(xo - 4, yo - 4, boatSprites[1][(walkDist >> 3) & 1]->getSprite());
			break;
		case Direction::ORD_RIGHT:
			// Riding to the right (Same as above)
			screen->render(xo - 4, yo - 4, boatSprites[1][((walkDist >> 3) & 1) + 2]->getSprite());
			break;
		case Direction::ORD_DOWN:
			// Riding downwards (Same as above)
			screen->render(xo - 4, yo - 4, boatSprites[0][(walkDist >> 3) & 1]->getSprite());
			break;
		default:
			throw new UnsupportedOperationException(u"dir must be defined when on world"_s);
	}

	if (passenger != nullptr) {
		passenger->render(screen);
	}
}

void Boat::tick() {
	if (isRemoved()) {
		return;
	}
	if (level != nullptr && level->getTile(x >> 4, y >> 4) == Tiles::get(u"lava"_s)) {
		hurt();
		if (isRemoved()) {
			return;
		}
	}

	// Moves the furniture in the correct direction.
	move(pushDir->getX(), pushDir->getY());
	pushDir = Direction::NONE;

	if (pushTime > 0) {
		pushTime--;
	} else {
		// Update pushTime by subtracting 1.
		multiPushTime = 0;
	}
}

void Boat::hurt() {
	if (isRemoved()) {
		return;
	}
	stopRiding(cast<Player>(passenger));
	die();
}

void Boat::die() {
	level->dropItem(x, y, Items::get(u"Boat"_s));
	Sound::play(u"monsterhurt"_s);
	Entity::die();
}

bool Boat::isInWater() {
	return instanceOf<WaterTile>(level->getTile(x >> 4, y >> 4));
}

bool Boat::isInLava() {
	return instanceOf<LavaTile>(level->getTile(x >> 4, y >> 4));
}

int Boat::getPushTimeDelay() {
	return isInWater() ? 2 : isInLava() ? 4 : 6;
}

void Boat::touchedBy(Entity* entity) {
	if (instanceOf<Player>(entity)) {
		tryPush(cast<Player>(entity));
	}
	if (instanceOf<Boat>(entity) && instanceOf<Player>(cast<Boat>(entity)->passenger)) {
		tryPush(cast<Player>(cast<Boat>(entity)->passenger));
	}
}

void Boat::syncPassengerState(Entity* passenger) {
	passenger->x = x;
	passenger->y = y;
	if (instanceOf<Mob>(passenger)) {
		cast<Mob>(passenger)->dir = dir;
		cast<Mob>(passenger)->walkDist = walkDist;
	}
}

bool Boat::canSwim() {
	return true;
}

bool Boat::rideTick(Player* passenger, Vector2* vec) {
	if (this->passenger != passenger) {
		return false;
	}

	if (unitMoveCounter >= STAMINA_COST_TIME) {
		passenger->payStamina(1);
		unitMoveCounter -= STAMINA_COST_TIME;
	}

	bool inLava = isInLava();
	bool inWater = isInWater();
	if (inLava) {
		if (Updater::tickCount % 2 != 0) {
			return true;
		} // A bit slower when in lava.
	} else if (!inWater && Updater::tickCount % 4 != 0) {
		return true;
	} // Slower when not in water.
	int xd = toInt(vec->x * MOVE_SPEED);
	int yd = toInt(vec->y * MOVE_SPEED);
	dir = Direction::getDirection(xd, yd);
	if (passenger->stamina > 0 && move(xd, yd)) {
		if (!(inWater || inLava) || (inLava && Updater::tickCount % 4 == 0) || (inWater && Updater::tickCount % 2 != 0)) {
			walkDist++;
		} // Slower the animation
		syncPassengerState(passenger);
		unitMoveCounter++;
	} else {
		if (passenger->dir != this->dir) {
			// Sync direction even not moved to render in consistent state
			syncPassengerState(passenger);
		}
		if (unitMoveCounter > 0) {
			// Simulation of resting
			unitMoveCounter--;
		}
	}
	return true;
}

Direction* Boat::getDir() {
	return dir;
}

bool Boat::isMoving() {
	return unitMoveCounter > 0;
}

bool Boat::startRiding(Player* player) {
	if (passenger == nullptr) {
		passenger = player;
		unitMoveCounter = 0;
		syncPassengerState(passenger);
		return true;
	} else {
		return false;
	}
}

void Boat::stopRiding(Player* player) {
	if (passenger == player) {
		passenger = nullptr;
		unitMoveCounter = 0; // reset counters
	}
}

} // namespace minicraft
