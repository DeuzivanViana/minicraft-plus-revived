#include "minicraft/entity/particle/SandParticle.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/gfx/SpriteLinker.h"

namespace minicraft {

SpriteLinker::LinkedSprite* SandParticle::sprite = nullptr;

void SandParticle::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();

	sprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"sand_footsteps"_s);
}

SandParticle::SandParticle(int x, int y) : Particle(x, y, 180 + (new Random())->nextInt(81) - 40, sprite) {}

} // namespace minicraft
