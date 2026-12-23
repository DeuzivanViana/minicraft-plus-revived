#include "minicraft/entity/particle/Particle.h"

#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

Particle::Particle(int x, int y, int xr, int lifetime, SpriteLinker::LinkedSprite* sprite) : Entity(xr, 1) {
	// Make a particle at the given coordinates

	this->x = x;
	this->y = y;
	this->lifetime = lifetime;
	this->sprite = sprite;
	time = 0;
}

Particle::Particle(int x, int y, int lifetime, SpriteLinker::LinkedSprite* sprite) : Particle(x, y, 1, lifetime, sprite) {}

void Particle::tick() {
	time++;
	if (time > lifetime) {
		remove();
		if (sprite != nullptr) {
			try {
				sprite->destroy();
			} catch (DestroyFailedException* e) {
				(void)e;
				Logging::SPRITE->trace(e);
			}
		}
	}
}

void Particle::render(Screen* screen) {
	screen->render(x, y, sprite);
}

bool Particle::isSolid() {
	return false;
}

} // namespace minicraft
