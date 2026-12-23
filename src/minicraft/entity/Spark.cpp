#include "minicraft/entity/Spark.h"

#include "minicraft/core/Game.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/AirWizard.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"

namespace minicraft {

Spark::Spark(AirWizard* owner, double xa, double ya) : Entity(0, 0) {
	sprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"spark"_s);

	this->owner = owner;
	xx = owner->x;
	yy = owner->y;
	this->xa = xa;
	this->ya = ya;

	// Max time = 389 ticks. Min time = 360 ticks.
	lifeTime = 60 * 6 + random->nextInt(30);
}

void Spark::tick() {
	time++;
	if (time >= lifeTime) {
		remove(); // Remove this from the world
		return;
	}
	// Move the spark:
	xx += xa;
	yy += ya;
	x = toInt(xx);
	y = toInt(yy);

	Player* player = getClosestPlayer();
	if (player != nullptr && player->isWithin(0, this)) {
		player->hurt(owner, 1);
	}
}

bool Spark::isSolid() {
	return false;
}

void Spark::render(Screen* screen) {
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

	sprite->setMirror(randmirror);
	screen->render(x - 4, y - 4 + 2, sprite->getSprite(), 0, false, Color::BLACK); // renders the shadow on the ground
	screen->render(x - 4, y - 4 - 2, sprite);                                      // Renders the spark
}

String Spark::getData() {
	return owner->eid + u""_s;
}

} // namespace minicraft
