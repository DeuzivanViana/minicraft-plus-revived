#pragma once

#include "minicraft/entity/particle/Particle.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class WaterParticle : public Particle {
	int destX = 0;
	int destY = 0;
	bool stopped = false;
	int stepCounter = 0;

public:
	WaterParticle(int x, int y, int lifetime, SpriteLinker::LinkedSprite* sprite, int destX, int destY);
	void tick() override;
};

} // namespace minicraft
