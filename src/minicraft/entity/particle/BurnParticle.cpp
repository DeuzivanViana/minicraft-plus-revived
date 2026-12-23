#include "minicraft/entity/particle/BurnParticle.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/gfx/SpriteLinker.h"

namespace minicraft {

SpriteLinker::LinkedSprite* BurnParticle::sprite = nullptr;

void BurnParticle::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();

	sprite = (new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Gui, u"hud"_s))->setSpriteDim(6, 2, 1, 1)->setMirror(3);
}

BurnParticle::BurnParticle(int x, int y) : Particle(x, y, 30, sprite) {}

} // namespace minicraft
