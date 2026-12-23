#include "minicraft/entity/FireSpark.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/ObsidianKnight.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"

namespace minicraft {

SpriteLinker::LinkedSprite* FireSpark::sprite = nullptr;

void FireSpark::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();

	sprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"spark"_s);
}

FireSpark::FireSpark(ObsidianKnight* owner, double xa, double ya) : Entity(0, 0) {
	this->owner = owner;
	xx = owner->x;
	yy = owner->y;
	this->xa = xa;
	this->ya = ya;

	// Max time = 199 ticks. Min time = 180 ticks.
	lifeTime = 60 * 3 + random->nextInt(20);
}

void FireSpark::tick() {
	time++;
	if (time >= lifeTime) {
		remove(); // Remove this from the world
		return;
	}

	if (stopped) {
		stoppedTime++;
		if (stoppedTime >= 50) { // Despawn if the spark has been stopped for 50 ticks.
			remove();
			return;
		}
	} else {
		move();
	}

	Player* player = getClosestPlayer();
	if (player != nullptr) { // Failsafe if player dies in a fire spark.
		if (player->isWithin(0, this)) {
			player->burn(5); // Burn the player for 5 seconds
		}
	}
}

bool FireSpark::move() {
	// Moving the spark:
	// Real coordinate (int) fields: x, y
	// Virtual coordinate (double) fields: xx, yy
	// Entity real movement on the world is based on real coordinates,
	// but this entity moves in a smaller scale, thus double virtual coordinates are used.
	// However, practically it may have not moved a full unit/"pixel",
	// so this is not quite perfect, but should be enough and negligible
	// at the moment, to simply the situation.
	xx += xa; // Final position
	yy += ya;
	// This kind of difference is handled due to errors by flooring.
	// New real coordinates are calculated and saved by #move
	bool moved = move(toInt(xx) - x, toInt(yy) - y);
	if (!moved) {
		this->stopped = true;
	} // Suppose and assume it is fully stopped
	return moved;
}

bool FireSpark::isSolid() {
	return false;
}

void FireSpark::render(Screen* screen) {
	int randmirror = 0;

	// If we are in a menu, or we are on a server.
	if (Game::getDisplay() == nullptr) {
		// The blinking effect.
		if (time >= lifeTime - 6 * 20) {
			if (time / 6 % 2 == 0) {
				return;
			} // If time is divisible by 12, then skip the rest of the code.
		}

		randmirror = random->nextInt(4);
	}

	int xt = 8;
	int yt = 13;

	screen->render(x - 4, y - 4 + 2, sprite->getSprite(), randmirror, false, Color::BLACK); // renders the shadow on the ground
	screen->render(x - 4, y - 4 - 2, sprite->getSprite(), randmirror, false, Color::RED);   // Renders the spark
}

String FireSpark::getData() {
	return owner->eid + u""_s;
}

} // namespace minicraft
