#include "minicraft/entity/particle/FireParticle.h"

#include "minicraft/gfx/SpriteLinker.h"

namespace minicraft {

FireParticle::FireParticle(int x, int y)
	: Particle(x, y, 30, (new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Gui, u"hud"_s))->setSpriteDim(4, 2, 1, 1)) {}

} // namespace minicraft
