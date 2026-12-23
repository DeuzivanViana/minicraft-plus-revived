#pragma once

#include "minicraft/entity/particle/Particle.h"
#include "runtime/Runtime.h"

namespace minicraft {

class FireParticle : public Particle {
public:
	/// This is used for Spawners, when they spawn an entity.

	/**
	 * Creates a new particle at the given position. It has a lifetime of 30 ticks
	 * and a fire looking sprite.
	 * @param x X map position
	 * @param y Y map position
	 */
	FireParticle(int x, int y);
};

} // namespace minicraft
