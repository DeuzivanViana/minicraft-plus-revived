#include "minicraft/entity/particle/WaterParticle.h"

#include "minicraft/gfx/SpriteLinker.h"

namespace minicraft {

WaterParticle::WaterParticle(int x, int y, int lifetime, SpriteLinker::LinkedSprite* sprite, int destX, int destY)
	: Particle(x, y, lifetime, sprite) {
	this->destX = destX;
	this->destY = destY;
	this->stopped = false;
	this->stepCounter = 0;
}

void WaterParticle::tick() {
	if (!stopped) {
		stepCounter++;

		if (x == destX && y == destY) {
			stopped = true;
		} else if (stepCounter % 2 == 0) {
			int dx = Integer::compare(destX, x);
			int dy = Integer::compare(destY, y);
			move(dx, dy);

			if (x == destX && y == destY) {
				stopped = true;
			}
		}
	}

	Particle::tick();
}

} // namespace minicraft
