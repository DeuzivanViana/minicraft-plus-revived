#pragma once

#include "minicraft/entity/mob/PassiveMob.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Pig : public PassiveMob {
	static Array<Array<SpriteLinker::LinkedSprite*>> sprites;

public:
	/**
	 * Creates a pig.
	 */
	Pig();
	void die() override;
	using MobAi::die;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
