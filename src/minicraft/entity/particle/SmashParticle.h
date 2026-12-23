#pragma once

#include "minicraft/entity/particle/Particle.h"
#include "runtime/Runtime.h"

namespace minicraft {

class SmashParticle : public Particle {
public:
	/**
	 * Creates a smash particle at the given position. Has a lifetime of 10 ticks.
	 * Will also play a monsterhurt sound when created.
	 * @param x X map position
	 * @param y Y map position
	 */
	SmashParticle(int x, int y);
};

} // namespace minicraft
