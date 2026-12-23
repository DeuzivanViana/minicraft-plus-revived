#pragma once

#include "minicraft/entity/particle/Particle.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class SandParticle : public Particle {
public:
	static SpriteLinker::LinkedSprite* sprite;

	/**
	 * Creating a sand particle.
	 * @param x X map position
	 * @param y Y map position
	 */
	SandParticle(int x, int y);

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
