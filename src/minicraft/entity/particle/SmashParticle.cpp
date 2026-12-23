#include "minicraft/entity/particle/SmashParticle.h"

#include "minicraft/gfx/SpriteLinker.h"

namespace minicraft {

SmashParticle::SmashParticle(int x, int y)
	: Particle(x, y, 10, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"smash"_s)) {}

} // namespace minicraft
