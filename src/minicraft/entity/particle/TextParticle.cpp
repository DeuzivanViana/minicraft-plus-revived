#include "minicraft/entity/particle/TextParticle.h"

#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/FontStyle.h"
#include "minicraft/gfx/Screen.h"

namespace minicraft {

TextParticle::TextParticle(String msg, int x, int y, int col) : Particle(x, y, msg.length(), 60, (SpriteLinker::LinkedSprite*)nullptr) {
	style = (new FontStyle(col))->setShadowType(Color::BLACK, false);
	this->msg = msg;
	xx = x; // Assigns x pos
	yy = y; // Assigns y pos
	zz = 2; // Assigns z pos to be 2

	// Assigns x,y,z acceleration:
	xa = random->nextGaussian() * 0.3;
	ya = random->nextGaussian() * 0.2;
	za = random->nextFloat() * 0.7 + 2;
}

void TextParticle::tick() {
	Particle::tick();

	// Move the particle according to the acceleration
	xx += xa;
	yy += ya;
	zz += za;
	if (zz < 0) {
		// If z pos if less than 0, alter accelerations...
		zz = 0;
		za *= -0.5;
		xa *= 0.6;
		ya *= 0.6;
	}
	za -= 0.15; // za decreases by 0.15 every tick.
	// Truncate x and y coordinates to integers:
	x = toInt(xx);
	y = toInt(yy);
}

void TextParticle::render(Screen* screen) {
	style->setXPos(x - msg.length() * 4)->setYPos(y - toInt(zz))->draw(msg, screen);
}

String TextParticle::getData() {
	return msg + u":"_s + style->getColor();
}

} // namespace minicraft
