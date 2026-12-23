#pragma once

#include "minicraft/entity/particle/Particle.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class BurnParticle : public Particle {
	/// This is used for Spawners, when they spawn an entity.
	static SpriteLinker::LinkedSprite* sprite;

public:
	/**
	 * Creates a new particle at the given position. It has a lifetime of 30 ticks
	 * and a fire looking sprite.
	 * @param x X map position
	 * @param y Y map position
	 */
	BurnParticle(int x, int y);

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
